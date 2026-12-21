/**
  ******************************************************************************
  * @file    main.c
  * @brief   野火指南者 STM32F103VET6 + ILI9341 + DHT11
  *          让液晶屏亮起，显示传感器温湿度，KEY1 切换两个分屏
  *
  *          分屏1：实时监测（当前温度/湿度/状态/采样次数）
  *          分屏2：数据统计（温度/湿度历史最高最低 + 运行时间）
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "systick.h"
#include "lcd.h"
#include "dht11.h"
#include "key.h"
#include "app.h"

#define SAMPLE_INTERVAL_MS  2000     /* DHT11 采样间隔 >= 2s（手册要求） */
#define REFRESH_INTERVAL_MS  500     /* 屏幕刷新周期 */

int main(void)
{
    uint8_t  screen = 0;              /* 当前分屏: 0=实时监测, 1=数据统计 */
    uint32_t last_sample = 0;
    uint32_t last_refresh = 0;
    uint32_t last_second = 0;
    uint8_t  key;

    /* ---------- 外设初始化 ---------- */
    SysTick_Init();                   /* 1ms 精准时基 */
    LCD_Init();                       /* FSMC + ILI9341，背光在系统初始化时已点亮 */
    KEY_Init();
    DHT11_Init();
    APP_Init();

    /* ---------- 上电立即显示主界面，不等开机画面/不阻塞 ---------- */
    APP_RefreshScreen(screen);        /* 立刻画出温湿度界面框架（初值 0.0） */
    last_sample = millis();           /* 以当前时刻为基准：2s 后（DHT11 稳定）首次采集真实值 */

    while (1) {
        uint32_t now = millis();

        /* 1) 按键切换分屏 */
        key = KEY_Scan();
        if (key == KEY_1) {
            screen ^= 1;              /* 0 <-> 1 切换 */
            APP_RefreshScreen(screen);
        }

        /* 2) 每秒更新运行时间 */
        if ((now - last_second) >= 1000) {
            last_second = now;
            g_run_sec++;
        }

        /* 3) 每 2 秒采集一次温湿度 */
        if ((now - last_sample) >= SAMPLE_INTERVAL_MS) {
            last_sample = now;
            if (DHT11_Read(&g_th) == 0) {
                g_sensor_ok = 1;
                APP_UpdateData();
            } else {
                g_sensor_ok = 0;       /* 读取失败：显示异常，保留上次数据 */
            }
        }

        /* 4) 定时刷新当前分屏 */
        if ((now - last_refresh) >= REFRESH_INTERVAL_MS) {
            last_refresh = now;
            APP_RefreshScreen(screen);
        }
    }
}
