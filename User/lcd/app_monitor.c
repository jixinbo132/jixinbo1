/**
 * @file    app_monitor.c
 * @brief   温湿度双分屏监测模块（适配 FreeRTOS 标准库根工程）
 *
 * 设计要点（与原工程兼容）：
 *  - DHT11 数据由原 Task_DHT11 通过 MONITOR_SetSensor() 推送，本模块绝不读单总线
 *  - 时基用 FreeRTOS 的 xTaskGetTickCount()，不占用 SysTick、不新增时基
 *  - 背光/FSMC/复位全部由 bsp_lcd 一处配置，模块不碰硬件寄存器
 *  - KEY2(PC13) 高电平有效（外部下拉），做边沿检测切屏，不读/清 EXTI 事件标志
 *  - 中文字库来自 font_cn.c，显示函数基于 LCD_DrawPoint
 *  - 屏幕按 LCD_WIDTH/LCD_HEIGHT 自适应（竖屏 240x320 / 横屏 320x240 均可）
 */
#include "app_monitor.h"
#include "bsp_lcd.h"
#include "gfx.h"
#include "font_cn.h"
#include "app_config.h"
#include "app_ui.h"
#include "FreeRTOS.h"
#include "task.h"

#if USE_TOUCH
#include "bsp_touch.h"
#endif
#if USE_TPAD
#include "bsp_tpad.h"
#endif
#if USE_PEDOMETER
#include "app_pedometer.h"
#endif

#include <string.h>

MonitorStats_t g_monitor;

/* ---------- 内部状态 ---------- */
static uint8_t  s_screen = 0;
static uint8_t  s_aborted = 0;        /* abort 虚拟按键：暂停采集与刷新 */
static DHT11_Data s_dht;              /* 最近一次传感器数据 */
static volatile uint8_t s_has_data = 0;
static uint8_t  s_key_prev = 0;       /* KEY2 高电平有效，默认未按下 */

/* ---------- 中文显示辅助（基于 LCD_DrawPoint） ---------- */
static void CN_ShowChar16(uint16_t x, uint16_t y, uint16_t idx,
                          uint16_t fg, uint16_t bg)
{
    uint8_t col, row, bit;
    uint32_t base = (uint32_t)idx * 32;
    for (row = 0; row < 16; row++) {
        uint8_t h = hz_16x16[base + row * 2];
        uint8_t l = hz_16x16[base + row * 2 + 1];
        for (col = 0; col < 8; col++) {
            bit = (h >> (7 - col)) & 0x01;
            LCD_DrawPoint((uint16_t)(x + col),   (uint16_t)(y + row), bit ? fg : bg);
            bit = (l >> (7 - col)) & 0x01;
            LCD_DrawPoint((uint16_t)(x + 8 + col), (uint16_t)(y + row), bit ? fg : bg);
        }
    }
}

static void CN_ShowStr(uint16_t x, uint16_t y, const uint16_t *idx, uint8_t n,
                       uint16_t fg, uint16_t bg)
{
    uint8_t i;
    for (i = 0; i < n; i++)
        CN_ShowChar16((uint16_t)(x + (uint16_t)i * 16), y, idx[i], fg, bg);
}

static void CN_ShowBigChar(uint16_t x, uint16_t y, char ch,
                           uint16_t fg, uint16_t bg)
{
    uint8_t col, row, bit, idx;
    if (ch >= '0' && ch <= '9') idx = (uint8_t)(ch - '0');
    else if (ch == '.') idx = 10;
    else if (ch == '-') idx = 11;
    else if (ch == 'C') idx = 12;
    else if (ch == '%') idx = 13;
    else idx = 14;

    for (row = 0; row < 32; row++) {
        uint8_t h = big_16x32[idx * 64 + row * 2];
        uint8_t l = big_16x32[idx * 64 + row * 2 + 1];
        for (col = 0; col < 8; col++) {
            bit = (h >> (7 - col)) & 0x01;
            LCD_DrawPoint((uint16_t)(x + col),   (uint16_t)(y + row), bit ? fg : bg);
            bit = (l >> (7 - col)) & 0x01;
            LCD_DrawPoint((uint16_t)(x + 8 + col), (uint16_t)(y + row), bit ? fg : bg);
        }
    }
}

static void CN_ShowBigStr(uint16_t x, uint16_t y, const char *str,
                          uint16_t fg, uint16_t bg)
{
    while (*str) {
        CN_ShowBigChar(x, y, *str, fg, bg);
        x = (uint16_t)(x + 16);
        str++;
    }
}

static void ShowTemp(uint16_t x, uint16_t y, int16_t v10, uint16_t fg, uint16_t bg)
{
    char b[8];
    int16_t v = v10;
    uint8_t neg = 0;
    if (v < 0) { neg = 1; v = (int16_t)-v; }
    b[0] = neg ? '-' : ' ';
    b[1] = (char)('0' + (v / 100) % 10);
    b[2] = (char)('0' + (v / 10) % 10);
    b[3] = '.';
    b[4] = (char)('0' + v % 10);
    b[5] = 'C';
    b[6] = '\0';
    CN_ShowBigStr(x, y, b, fg, bg);
}

static void ShowHumi(uint16_t x, uint16_t y, uint16_t v10, uint16_t fg, uint16_t bg)
{
    char b[7];
    b[0] = (char)('0' + (v10 / 100) % 10);
    b[1] = (char)('0' + (v10 / 10) % 10);
    b[2] = '.';
    b[3] = (char)('0' + v10 % 10);
    b[4] = '%';
    b[5] = '\0';
    CN_ShowBigStr(x, y, b, fg, bg);
}

/* ---------- 常用词组（来自 font_cn.h） ---------- */
static const uint16_t W_TEMP[]   = {HZ_WEN, HZ_DU};
static const uint16_t W_HUMI[]   = {HZ_SHI, HZ_DU};
static const uint16_t W_STATUS[] = {HZ_ZHUANG, HZ_TAI};
static const uint16_t W_NORMAL[] = {HZ_ZHENG, HZ_CHANG};
static const uint16_t W_ERROR[]  = {HZ_YI, HZ_CHANG};
static const uint16_t W_SAMPLE[] = {HZ_CAI, HZ_YANG, HZ_CI, HZ_SHU};
static const uint16_t W_TITLE1[] = {HZ_WEN,HZ_SHI,HZ_DU,HZ_SHI_SHI,
                                    HZ_SHI_JIAN,HZ_JIAN,HZ_CE};
static const uint16_t W_TITLE2[] = {HZ_WEN,HZ_SHI,HZ_DU,HZ_SHU,
                                    HZ_JU,HZ_TONG,HZ_JI};
static const uint16_t W_TMAX[]   = {HZ_ZUI,HZ_GAO,HZ_WEN,HZ_DU};
static const uint16_t W_TMIN[]   = {HZ_ZUI,HZ_DI,HZ_WEN,HZ_DU};
static const uint16_t W_HMAX[]   = {HZ_ZUI,HZ_GAO,HZ_SHI,HZ_DU};
static const uint16_t W_HMIN[]   = {HZ_ZUI,HZ_DI,HZ_SHI,HZ_DU};
static const uint16_t W_RUN[]    = {HZ_YUN,HZ_XING};
static const uint16_t W_SECOND[] = {HZ_MIAO};
/* 署名：季新博 + 学号 */
static const uint16_t W_NAME[]   = {HZ_JI_NAME, HZ_XIN, HZ_BO};

/* ---------- 分屏绘制（按屏幕尺寸自适应） ---------- */
static void DrawScreen0(void)
{
    int16_t t10 = (int16_t)(s_dht.temp_int * 10 + s_dht.temp_dec);
    uint16_t h10 = (uint16_t)(s_dht.humi_int * 10 + s_dht.humi_dec);

    LCD_Clear(LCD_COLOR_BLACK);
    LCD_Fill(0, 0, LCD_WIDTH - 1, 34, LCD_COLOR_BLUE);
    CN_ShowStr(8, 9, W_TITLE1, 7, LCD_COLOR_WHITE, LCD_COLOR_BLUE);

    LCD_Fill(0, 40, LCD_WIDTH - 1, 118, LCD_COLOR_DARK);
    CN_ShowStr(16, 52, W_TEMP, 2, LCD_COLOR_GRAY, LCD_COLOR_DARK);
    ShowTemp(96, 44, g_monitor.sensor_ok ? t10 : 0, LCD_COLOR_RED, LCD_COLOR_DARK);

    LCD_Fill(0, 124, LCD_WIDTH - 1, 202, LCD_COLOR_DARK);
    CN_ShowStr(16, 136, W_HUMI, 2, LCD_COLOR_GRAY, LCD_COLOR_DARK);
    ShowHumi(96, 128, g_monitor.sensor_ok ? h10 : 0, LCD_COLOR_CYAN, LCD_COLOR_DARK);

    LCD_Fill(0, 208, LCD_WIDTH - 1, LCD_HEIGHT - 1, LCD_COLOR_BLACK);
    CN_ShowStr(8, 218, W_STATUS, 2, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowString(40, 218, ":", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 2);
    if (g_monitor.sensor_ok)
        CN_ShowStr(56, 218, W_NORMAL, 2, LCD_COLOR_GREEN, LCD_COLOR_BLACK);
    else
        CN_ShowStr(56, 218, W_ERROR, 2, LCD_COLOR_RED, LCD_COLOR_BLACK);
    CN_ShowStr(140, 218, W_SAMPLE, 4, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowNum(204, 218, (int32_t)g_monitor.sample_count, 4,
                LCD_COLOR_YELLOW, LCD_COLOR_BLACK, 1);
}

static void DrawScreen1(void)
{
    LCD_Clear(LCD_COLOR_BLACK);
    LCD_Fill(0, 0, LCD_WIDTH - 1, 34, LCD_COLOR_BLUE);
    CN_ShowStr(8, 9, W_TITLE2, 7, LCD_COLOR_WHITE, LCD_COLOR_BLUE);

    CN_ShowStr(12, 50, W_TMAX, 4, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowString(76, 50, ":", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 2);
    ShowTemp(88, 40, g_monitor.temp_max, LCD_COLOR_RED, LCD_COLOR_BLACK);

    CN_ShowStr(12, 86, W_TMIN, 4, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowString(76, 86, ":", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 2);
    ShowTemp(88, 76, g_monitor.temp_min, LCD_COLOR_RED, LCD_COLOR_BLACK);

    LCD_Fill(12, 122, (uint16_t)(LCD_WIDTH - 12), 123, LCD_COLOR_GRAY);

    CN_ShowStr(12, 136, W_HMAX, 4, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowString(76, 136, ":", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 2);
    ShowHumi(88, 126, g_monitor.humi_max, LCD_COLOR_CYAN, LCD_COLOR_BLACK);

    CN_ShowStr(12, 172, W_HMIN, 4, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowString(76, 172, ":", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 2);
    ShowHumi(88, 162, g_monitor.humi_min, LCD_COLOR_CYAN, LCD_COLOR_BLACK);

    LCD_Fill(0, 208, LCD_WIDTH - 1, LCD_HEIGHT - 1, LCD_COLOR_BLACK);
    CN_ShowStr(8, 218, W_RUN, 2, LCD_COLOR_GRAY, LCD_COLOR_BLACK);
    GFX_ShowString(40, 218, ":", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 2);
    GFX_ShowNum(48, 218, (int32_t)g_monitor.run_sec, 5,
                LCD_COLOR_YELLOW, LCD_COLOR_BLACK, 1);
    CN_ShowStr(96, 218, W_SECOND, 1, LCD_COLOR_GRAY, LCD_COLOR_BLACK);

#if USE_PEDOMETER
    /* 统计分屏右侧显示实时步频（步/分钟） */
    GFX_ShowString(136, 218, "SPM:", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 1);
    GFX_ShowNum(164, 218, (int32_t)PEDO_GetSpm(), 3,
                LCD_COLOR_GREEN, LCD_COLOR_BLACK, 2);
#endif
}

static void Refresh(void)
{
    if (s_screen == 0) DrawScreen0();
    else               DrawScreen1();

    /* 署名：姓名(16x16 汉字) + 学号(ASCII)，位于状态栏下沿、按钮区上方 */
    CN_ShowStr(8, 232, W_NAME, 3, LCD_COLOR_WHITE, LCD_COLOR_BLACK);
    GFX_ShowString(56, 236, "249051191015",
                   LCD_COLOR_YELLOW, LCD_COLOR_BLACK, 1);

#if USE_PEDOMETER
    /* 计步常驻行：署名右侧显示步数 + 行走/静止，两个分屏共用 */
    if (PEDO_IsReady()) {
        GFX_ShowString(140, 236, "STEP:", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 1);
        GFX_ShowNum(170, 236, (int32_t)PEDO_GetSteps(), 5,
                    LCD_COLOR_YELLOW, LCD_COLOR_BLACK, 1);
        GFX_ShowString(204, 236, PEDO_IsWalking() ? "WALK" : "IDLE",
                       PEDO_IsWalking() ? LCD_COLOR_GREEN : LCD_COLOR_GRAY,
                       LCD_COLOR_BLACK, 1);
    } else {
        GFX_ShowString(140, 236, "MPU6050 N/A",
                       LCD_COLOR_RED, LCD_COLOR_BLACK, 1);
    }
#endif

    /* 暂停提示移到标题栏右侧（蓝底），避免遮住署名行与计步行 */
    if (s_aborted) {
        GFX_ShowString(140, 12, "ABORT: paused",
                       LCD_COLOR_YELLOW, LCD_COLOR_BLUE, 1);
    }

    /* 两个虚拟按键是常驻控件，每次全屏刷新后必须重绘 */
    UI_DrawButtons();
}

/* ---------- 公开接口 ---------- */
void MONITOR_Init(void)
{
    memset((void *)&g_monitor, 0, sizeof(g_monitor));
    g_monitor.temp_max = -999;
    g_monitor.temp_min = 999;
    g_monitor.humi_min = 9999;
    s_screen = 0;
    s_aborted = 0;
    s_has_data = 0;

    LCD_Init();                 /* 背光/FSMC/复位/初始化序列，一处配置 */
    UI_Init();
#if USE_TOUCH
    Touch_Init();               /* XPT2046：PE0/PE2/PE3/PD13/PE4 */
#endif
#if USE_TPAD
    TPAD_Init();                /* 可选拓展：PA0 / TIM2_CH1 */
#endif
    memset((void *)&s_dht, 0, sizeof(s_dht));

    /* KEY2 = PC13，外部下拉、浮空输入；高电平=按下 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    s_key_prev = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);

    Refresh();                  /* 上电立即显示主界面（含 back/abort 按钮） */
}

void MONITOR_SetSensor(const DHT11_Data *d, uint8_t ok)
{
    int16_t t10;
    uint16_t h10;

    if (d) {
        s_dht = *d;
        s_has_data = 1;
    }
    g_monitor.sensor_ok = ok;

    if (ok && s_has_data) {
        t10 = (int16_t)(s_dht.temp_int * 10 + s_dht.temp_dec);
        h10 = (uint16_t)(s_dht.humi_int * 10 + s_dht.humi_dec);
        if (t10 > g_monitor.temp_max) g_monitor.temp_max = t10;
        if (t10 < g_monitor.temp_min) g_monitor.temp_min = t10;
        if (h10 > g_monitor.humi_max) g_monitor.humi_max = h10;
        if (h10 < g_monitor.humi_min) g_monitor.humi_min = h10;
        g_monitor.sample_count++;
    }
}

void MONITOR_Task(void *arg)
{
    TickType_t last_sec, last_refresh;
    uint8_t key;

    (void)arg;
    MONITOR_Init();
    last_sec = xTaskGetTickCount();
    last_refresh = xTaskGetTickCount();

    for (;;) {
        /* ---- 电阻触摸：采集坐标、命中 back/abort，60ms 防抖 ---- */
#if USE_TOUCH
        UI_ProcessTouch();
        {
            ButtonID_t ev = UI_GetLastEvent();
            if (ev != BTN_NONE) {
                if (ev == BTN_BACK) {
                    s_screen = 0;          /* 回到实时监测分屏 */
                    s_aborted = 0;        /* 恢复温湿度采集 */
                } else if (ev == BTN_ABORT) {
                    s_aborted = 1;        /* 暂停采集与刷新 */
                }
#if USE_PEDOMETER
                PEDO_SetPaused(s_aborted);   /* abort 同时暂停计步采样 */
#endif
                UI_ClearEvent();
                Refresh();                 /* 立即反映状态（含按钮重绘） */
            }
        }
#endif

        /* KEY2 边沿检测：高电平按下切屏（不读/清 EXTI 事件标志） */
        key = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);
        if (!s_key_prev && key) {
            s_screen ^= 1;
            Refresh();
        }
        s_key_prev = key;

        /* 运行时间每秒累计 */
        if ((xTaskGetTickCount() - last_sec) >= (1000 / portTICK_PERIOD_MS)) {
            last_sec = xTaskGetTickCount();
            g_monitor.run_sec++;
        }

        /* 每 500ms 刷新当前分屏；abort 状态下暂停自动刷新 */
        if (!s_aborted &&
            (xTaskGetTickCount() - last_refresh) >= (500 / portTICK_PERIOD_MS)) {
            last_refresh = xTaskGetTickCount();
            Refresh();
        } else if (s_aborted) {
            last_refresh = xTaskGetTickCount();   /* 恢复时不会立刻补刷 */
        }

        vTaskDelay(20 / portTICK_PERIOD_MS);   /* 20ms 轮询 */
    }
}

uint8_t MONITOR_IsAborted(void)
{
    return s_aborted;
}

uint8_t MONITOR_GetScreen(void)
{
    return s_screen;
}
