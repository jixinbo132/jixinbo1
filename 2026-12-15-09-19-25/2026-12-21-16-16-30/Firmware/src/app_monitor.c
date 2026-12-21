/**
 * @file    app_monitor.c
 * @brief   温湿度双分屏监测模块（移植自独立工程，改为标准库/模块化接口）
 *
 * 设计要点（与原工程兼容）：
 *  - 底层只用原有 API：bsp_lcd.h / gfx.h / bsp_dht11.h / app_ui.h(UI_Millis)
 *  - 不占用 SysTick，不冲突原工程的 LCD_Delay_ms 软件延时
 *  - 中文字库来自 font_cn.c，显示函数在本文件内实现
 *  - 屏幕按当前 LCD_WIDTH/LCD_HEIGHT 自适应（竖屏240x320 / 横屏320x240 均可）
 */
#include "app_monitor.h"
#include "bsp_lcd.h"
#include "gfx.h"
#include "font_cn.h"
#include "app_ui.h"

#include <string.h>

MonitorStats_t g_monitor;

/* ---------- 本模块内部状态 ---------- */
static uint8_t  s_screen = 0;        /* 0=实时监测, 1=数据统计 */
static uint32_t s_last_sample = 0;
static uint32_t s_last_refresh = 0;
static uint32_t s_last_sec = 0;
static DHT11_Data_t s_dht;
static uint8_t  s_key_prev = 1;      /* KEY2 默认未按下(上拉) */

/* ---------- 中文显示辅助（基于 LCD_DrawPoint） ---------- */
/** 16x16 点阵汉字 */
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
            LCD_DrawPoint((uint16_t)(x + col),     (uint16_t)(y + row), bit ? fg : bg);
            bit = (l >> (7 - col)) & 0x01;
            LCD_DrawPoint((uint16_t)(x + 8 + col), (uint16_t)(y + row), bit ? fg : bg);
        }
    }
}

/** 显示一串汉字 */
static void CN_ShowStr(uint16_t x, uint16_t y, const uint16_t *idx, uint8_t n,
                       uint16_t fg, uint16_t bg)
{
    uint8_t i;
    for (i = 0; i < n; i++) {
        CN_ShowChar16((uint16_t)(x + (uint16_t)i * 16), y, idx[i], fg, bg);
    }
}

/** 16x32 大字符（数字/.-C%） */
static void CN_ShowBigChar(uint16_t x, uint16_t y, char ch,
                           uint16_t fg, uint16_t bg)
{
    uint8_t col, row, bit, idx;
    if (ch >= '0' && ch <= '9') idx = (uint8_t)(ch - '0');
    else if (ch == '.') idx = 10;
    else if (ch == '-') idx = 11;
    else if (ch == 'C') idx = 12;
    else if (ch == '%') idx = 13;
    else idx = 14;   /* 空格 */

    for (row = 0; row < 32; row++) {
        uint8_t h = big_16x32[idx * 64 + row * 2];
        uint8_t l = big_16x32[idx * 64 + row * 2 + 1];
        for (col = 0; col < 8; col++) {
            bit = (h >> (7 - col)) & 0x01;
            LCD_DrawPoint((uint16_t)(x + col),     (uint16_t)(y + row), bit ? fg : bg);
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

/** 大字显示带一位小数：如 26.5C / 58.0% */
static void ShowTemp(uint16_t x, uint16_t y, int16_t v10, uint16_t fg, uint16_t bg)
{
    char b[8];
    int16_t v = v10;
    uint8_t neg = 0;
    if (v < 0) { neg = 1; v = (uint8_t)-v; }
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

/* ---------- 常用词组索引（来自 font_cn.h） ---------- */
static const uint16_t W_TEMP[]   = {HZ_WEN, HZ_DU};
static const uint16_t W_HUMI[]   = {HZ_SHI, HZ_DU};
static const uint16_t W_STATUS[] = {HZ_ZHUANG, HZ_TAI};
static const uint16_t W_NORMAL[] = {HZ_ZHENG, HZ_CHANG};
static const uint16_t W_ERROR[]  = {HZ_YI, HZ_CHANG};
static const uint16_t W_SAMPLE[] = {HZ_CAI, HZ_YANG, HZ_CI, HZ_SHU};
static const uint16_t W_TITLE1[] = {HZ_WEN,HZ_SHI,HZ_DU,HZ_SHI_SHI,
                                    HZ_SHI_JIAN,HZ_JIAN,HZ_CE};      /* 温湿度实时监测 */
static const uint16_t W_TITLE2[] = {HZ_WEN,HZ_SHI,HZ_DU,HZ_SHU,
                                    HZ_JU,HZ_TONG,HZ_JI};            /* 温湿度数据统计 */
static const uint16_t W_TMAX[]   = {HZ_ZUI,HZ_GAO,HZ_WEN,HZ_DU};     /* 最高温度 */
static const uint16_t W_TMIN[]   = {HZ_ZUI,HZ_DI,HZ_WEN,HZ_DU};      /* 最低温度 */
static const uint16_t W_HMAX[]   = {HZ_ZUI,HZ_GAO,HZ_SHI,HZ_DU};     /* 最高湿度 */
static const uint16_t W_HMIN[]   = {HZ_ZUI,HZ_DI,HZ_SHI,HZ_DU};      /* 最低湿度 */
static const uint16_t W_RUN[]    = {HZ_YUN,HZ_XING};                 /* 运行 */
static const uint16_t W_SECOND[] = {HZ_MIAO};                        /* 秒 */

/* ---------- 分屏绘制（按当前屏幕尺寸自适应） ---------- */
static void DrawScreen0(void)
{
    int16_t t10 = (int16_t)(s_dht.temp_int * 10 + s_dht.temp_dec);
    uint16_t h10 = (uint16_t)(s_dht.humi_int * 10 + s_dht.humi_dec);

    LCD_Clear(LCD_COLOR_BLACK);

    /* 标题栏 */
    LCD_Fill(0, 0, LCD_WIDTH - 1, 34, LCD_COLOR_BLUE);
    CN_ShowStr(8, 9, W_TITLE1, 7, LCD_COLOR_WHITE, LCD_COLOR_BLUE);

    /* 温度区 / 湿度区 */
    LCD_Fill(0, 40, LCD_WIDTH - 1, 118, LCD_COLOR_DARK);
    CN_ShowStr(16, 52, W_TEMP, 2, LCD_COLOR_GRAY, LCD_COLOR_DARK);
    ShowTemp(96, 44, g_monitor.sensor_ok ? t10 : 0, LCD_COLOR_RED, LCD_COLOR_DARK);

    LCD_Fill(0, 124, LCD_WIDTH - 1, 202, LCD_COLOR_DARK);
    CN_ShowStr(16, 136, W_HUMI, 2, LCD_COLOR_GRAY, LCD_COLOR_DARK);
    ShowHumi(96, 128, g_monitor.sensor_ok ? h10 : 0, LCD_COLOR_CYAN, LCD_COLOR_DARK);

    /* 状态栏 */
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

    LCD_Fill(12, 122, LCD_WIDTH - 12, 123, LCD_COLOR_GRAY);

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
    GFX_ShowString(130, 218, "KEY2 switch", LCD_COLOR_GRAY, LCD_COLOR_BLACK, 1);
}

static void Refresh(void)
{
    if (s_screen == 0) DrawScreen0();
    else               DrawScreen1();
}

/* ---------- 公开接口 ---------- */
void MONITOR_Init(void)
{
    memset((void *)&g_monitor, 0, sizeof(g_monitor));
    g_monitor.temp_max = -999;
    g_monitor.temp_min = 999;
    g_monitor.humi_min = 9999;

    s_screen = 0;
    s_last_sample = UI_Millis();
    s_last_refresh = UI_Millis();
    s_last_sec = UI_Millis();

    /* KEY2 = PC13，上拉输入（按下为低） */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
    {
        GPIO_InitTypeDef g;
        g.GPIO_Pin = GPIO_Pin_13;
        g.GPIO_Mode = GPIO_Mode_IPU;
        GPIO_Init(GPIOC, &g);
    }
    s_key_prev = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);

    Refresh();   /* 上电立即显示主界面 */
}

void MONITOR_KeyScan(void)
{
    uint8_t key = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);
    if (s_key_prev && !key) {            /* 下降沿：按下 */
        s_screen ^= 1;
        Refresh();
    }
    s_key_prev = key;
}

void MONITOR_Tick(void)
{
    uint32_t now = UI_Millis();

    /* 每秒累计运行时间 */
    if ((now - s_last_sec) >= 1000) {
        s_last_sec = now;
        g_monitor.run_sec++;
    }

    /* 每 2 秒采集一次（DHT11 手册要求间隔 >= 2s） */
    if ((now - s_last_sample) >= 2000) {
        s_last_sample = now;
        if (DHT11_Read(&s_dht)) {
            int16_t t10 = (int16_t)(s_dht.temp_int * 10 + s_dht.temp_dec);
            uint16_t h10 = (uint16_t)(s_dht.humi_int * 10 + s_dht.humi_dec);
            g_monitor.sensor_ok = 1;
            if (t10 > g_monitor.temp_max) g_monitor.temp_max = t10;
            if (t10 < g_monitor.temp_min) g_monitor.temp_min = t10;
            if (h10 > g_monitor.humi_max) g_monitor.humi_max = h10;
            if (h10 < g_monitor.humi_min) g_monitor.humi_min = h10;
            g_monitor.sample_count++;
        } else {
            g_monitor.sensor_ok = 0;      /* 失败保留上次数据 */
        }
    }

    /* 每 500ms 刷新当前分屏 */
    if ((now - s_last_refresh) >= 500) {
        s_last_refresh = now;
        Refresh();
    }
}

uint8_t MONITOR_GetScreen(void)
{
    return s_screen;
}
