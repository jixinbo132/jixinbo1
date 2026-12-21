/**
  ******************************************************************************
  * @file    app.c
  * @brief   应用层：两个可切换分屏（实时监测 / 数据统计）的显示逻辑
  ******************************************************************************
  */
#include "app.h"
#include "lcd.h"
#include "font.h"
#include "systick.h"

/* 全局数据 */
DHT11_Data g_th;
uint8_t    g_sensor_ok = 0;
uint32_t   g_sample_count = 0;
uint32_t   g_run_sec = 0;
int16_t    g_temp_max = -999, g_temp_min = 999;   /* 温度 x10 */
uint16_t   g_humi_max = 0,    g_humi_min = 9999;   /* 湿度 x10 */

/* ---------- 常用词组（字库索引） ---------- */
static const uint16_t W_TEMP[]   = {HZ_WEN, HZ_DU};                       /* 温度 */
static const uint16_t W_HUMI[]   = {HZ_SHI, HZ_DU};                       /* 湿度 */
static const uint16_t W_STATUS[] = {HZ_ZHUANG, HZ_TAI};                   /* 状态 */
static const uint16_t W_NORMAL[] = {HZ_ZHENG, HZ_CHANG};                  /* 正常 */
static const uint16_t W_ERROR[]  = {HZ_YI, HZ_CHANG};                     /* 异常 */
static const uint16_t W_SAMPLE[] = {HZ_CAI, HZ_YANG, HZ_CI, HZ_SHU};      /* 采样次数 */
static const uint16_t W_RUN[]    = {HZ_YUN, HZ_XING};                     /* 运行 */
static const uint16_t W_SECOND[] = {HZ_MIAO};                             /* 秒 */
static const uint16_t W_TITLE1[] = {HZ_WEN,HZ_SHI,HZ_DU,HZ_SHI_SHI,
                                    HZ_SHI_JIAN,HZ_JIAN,HZ_CE};           /* 温湿度实时监测 */
static const uint16_t W_TITLE2[] = {HZ_WEN,HZ_SHI,HZ_DU,HZ_SHU,
                                    HZ_JU,HZ_TONG,HZ_JI};                 /* 温湿度数据统计 */
static const uint16_t W_TMAX[]   = {HZ_ZUI,HZ_GAO,HZ_WEN,HZ_DU};          /* 最高温度 */
static const uint16_t W_TMIN[]   = {HZ_ZUI,HZ_DI,HZ_WEN,HZ_DU};           /* 最低温度 */
static const uint16_t W_HMAX[]   = {HZ_ZUI,HZ_GAO,HZ_SHI,HZ_DU};          /* 最高湿度 */
static const uint16_t W_HMIN[]   = {HZ_ZUI,HZ_DI,HZ_SHI,HZ_DU};           /* 最低湿度 */

/** 显示一串汉字 */
static void ShowHz(uint16_t x, uint16_t y, const uint16_t *idx, uint8_t n,
                   uint16_t color, uint16_t bg)
{
    uint8_t i;
    for (i = 0; i < n; i++) {
        LCD_ShowChinese(x + (uint16_t)i * 16, y, idx[i], color, bg);
    }
}

/** 大字显示带一位小数的温度：如  26.5C */
static void ShowTemp(uint16_t x, uint16_t y, int16_t v10, uint16_t color, uint16_t bg)
{
    char b[7];
    int16_t v = v10;
    uint8_t neg = 0;
    if (v < 0) { neg = 1; v = -v; }
    b[0] = neg ? '-' : ' ';
    b[1] = (char)('0' + (v / 100) % 10);
    b[2] = (char)('0' + (v / 10) % 10);
    b[3] = '.';
    b[4] = (char)('0' + v % 10);
    b[5] = 'C';
    b[6] = '\0';
    LCD_ShowBigString(x, y, b, color, bg);
}

/** 大字显示带一位小数的湿度：如 58.0% */
static void ShowHumi(uint16_t x, uint16_t y, uint16_t v10, uint16_t color, uint16_t bg)
{
    char b[6];
    b[0] = (char)('0' + (v10 / 100) % 10);
    b[1] = (char)('0' + (v10 / 10) % 10);
    b[2] = '.';
    b[3] = (char)('0' + v10 % 10);
    b[4] = '%';
    b[5] = '\0';
    LCD_ShowBigString(x, y, b, color, bg);
}

void APP_Init(void)
{
    g_th.humi_int = 0; g_th.humi_dec = 0;
    g_th.temp_int = 0; g_th.temp_dec = 0; g_th.temp_neg = 0;
    g_sensor_ok = 0; g_sample_count = 0; g_run_sec = 0;
    g_temp_max = -999; g_temp_min = 999;
    g_humi_max = 0;    g_humi_min = 9999;
}

/** 开机画面 */
void APP_ShowSplash(void)
{
    static const uint16_t title[] = {HZ_WEN, HZ_SHI, HZ_DU, HZ_JIAN, HZ_CE};  /* 温湿度检测 */
    LCD_Clear(DK_BLUE);
    LCD_Fill(20, 82, LCD_WIDTH - 20, 84, CYAN);
    ShowHz(92, 40, title, 5, WHITE, DK_BLUE);
    LCD_ShowString(52, 106, "DHT11 TH Monitor", CYAN, DK_BLUE);
    LCD_ShowString(64, 134, "Fire ZHI Nan Zhe", WHITE, DK_BLUE);
    LCD_ShowString(104, 180, "Loading...", YELLOW, DK_BLUE);
}

/** 每次成功采集后更新极值与计数 */
void APP_UpdateData(void)
{
    int16_t t10 = (int16_t)(g_th.temp_int * 10 + g_th.temp_dec);
    uint16_t h10 = (uint16_t)(g_th.humi_int * 10 + g_th.humi_dec);
    if (g_th.temp_neg) t10 = -t10;

    if (t10 > g_temp_max) g_temp_max = t10;
    if (t10 < g_temp_min) g_temp_min = t10;
    if (h10 > g_humi_max) g_humi_max = h10;
    if (h10 < g_humi_min) g_humi_min = h10;
    g_sample_count++;
}

/** 刷新指定分屏：0=实时监测, 1=数据统计 */
void APP_RefreshScreen(uint8_t screen)
{
    int16_t t10 = (int16_t)(g_th.temp_int * 10 + g_th.temp_dec);
    uint16_t h10 = (uint16_t)(g_th.humi_int * 10 + g_th.humi_dec);
    if (g_th.temp_neg) t10 = -t10;

    LCD_Clear(BLACK);

    if (screen == 0) {
        /* ===== 分屏 1：实时监测 ===== */
        LCD_Fill(0, 0, LCD_WIDTH - 1, 34, DK_BLUE);
        ShowHz(8, 9, W_TITLE1, 7, WHITE, DK_BLUE);

        LCD_Fill(0, 40, LCD_WIDTH - 1, 118, 0x0810);       /* 温度区 */
        ShowHz(16, 52, W_TEMP, 2, GRAY, 0x0810);
        ShowTemp(96, 44, g_sensor_ok ? t10 : 0, RED, 0x0810);

        LCD_Fill(0, 124, LCD_WIDTH - 1, 202, 0x0810);      /* 湿度区 */
        ShowHz(16, 136, W_HUMI, 2, GRAY, 0x0810);
        ShowHumi(96, 128, g_sensor_ok ? h10 : 0, CYAN, 0x0810);

        LCD_Fill(0, 208, LCD_WIDTH - 1, 239, 0x010A);      /* 状态栏 */
        ShowHz(8, 218, W_STATUS, 2, GRAY, 0x010A);
        LCD_ShowChar8x16(40, 218, ':', GRAY, 0x010A);
        if (g_sensor_ok) ShowHz(56, 218, W_NORMAL, 2, GREEN, 0x010A);
        else             ShowHz(56, 218, W_ERROR, 2, RED, 0x010A);
        ShowHz(160, 218, W_SAMPLE, 4, GRAY, 0x010A);
        LCD_ShowChar8x16(224, 218, ':', GRAY, 0x010A);
        LCD_ShowNum(232, 218, g_sample_count, 4, YELLOW, 0x010A);

    } else {
        /* ===== 分屏 2：数据统计 ===== */
        LCD_Fill(0, 0, LCD_WIDTH - 1, 34, DK_BLUE);
        ShowHz(8, 9, W_TITLE2, 7, WHITE, DK_BLUE);

        ShowHz(12, 50, W_TMAX, 4, GRAY, BLACK);
        LCD_ShowChar8x16(76, 50, ':', GRAY, BLACK);
        ShowTemp(160, 40, g_temp_max, RED, BLACK);

        ShowHz(12, 86, W_TMIN, 4, GRAY, BLACK);
        LCD_ShowChar8x16(76, 86, ':', GRAY, BLACK);
        ShowTemp(160, 76, g_temp_min, RED, BLACK);

        LCD_Fill(12, 122, LCD_WIDTH - 12, 123, GRAY);

        ShowHz(12, 136, W_HMAX, 4, GRAY, BLACK);
        LCD_ShowChar8x16(76, 136, ':', GRAY, BLACK);
        ShowHumi(160, 126, g_humi_max, CYAN, BLACK);

        ShowHz(12, 172, W_HMIN, 4, GRAY, BLACK);
        LCD_ShowChar8x16(76, 172, ':', GRAY, BLACK);
        ShowHumi(160, 162, g_humi_min, CYAN, BLACK);

        LCD_Fill(0, 208, LCD_WIDTH - 1, 239, 0x010A);
        ShowHz(8, 218, W_RUN, 2, GRAY, 0x010A);
        LCD_ShowChar8x16(40, 218, ':', GRAY, 0x010A);
        LCD_ShowNum(48, 218, g_run_sec, 5, YELLOW, 0x010A);
        ShowHz(96, 218, W_SECOND, 1, GRAY, 0x010A);
        LCD_ShowString(160, 218, "KEY1 switch", GRAY, 0x010A);
    }
}
