/**
 * @file    main.c
 * @brief   野火指南者 · LCD / XPT2046 / DHT11 分阶段演示 + 温湿度双分屏模块
 * @details 两种互斥运行模式，由 app_config.h 的 USE_MONITOR 选择：
 *
 *          模式 A（USE_MONITOR=0，原工程行为不变）：
 *            阶段由 DEMO_PHASE 选择：
 *              1: LCD 基础显示（英文/数字）
 *              2: XPT2046 触摸 + back/abort 虚拟按键
 *              3: DHT11 温湿度显示
 *              4: 分屏显示
 *              USE_TPAD=1: 用 PA0 电容按键触发 back/abort
 *
 *          模式 B（USE_MONITOR=1，新模块）：
 *            中文字库 + 温湿度双分屏，KEY2(PC13) 切换，复用原工程的
 *            LCD / GFX / DHT11 / UI_Millis 底层，不额外占用 SysTick。
 */
#include "stm32f10x.h"
#include "app_config.h"
#include "bsp_lcd.h"
#include "gfx.h"
#include "bsp_led.h"
#include "app_ui.h"

#if USE_TOUCH
#include "bsp_touch.h"
#endif
#if USE_DHT11
#include "bsp_dht11.h"
#endif
#if USE_TPAD
#include "bsp_tpad.h"
#endif
#if USE_MONITOR
#include "app_monitor.h"
#endif

#include <stdio.h>
#include <string.h>

#if !USE_MONITOR
static char s_line1[32], s_line2[32], s_line3[32];
#endif

int main(void)
{
#if USE_MONITOR
    /* ==================== 模式 B：温湿度双分屏模块 ==================== */
    LED_Init();
    LCD_Init();
    UI_Init();
    DHT11_Init();
    MONITOR_Init();             /* 上电立即显示主界面，KEY2 切换 */

    while (1) {
        UI_Tick();              /* 维持 UI_Millis() 时基（模块复用） */
        MONITOR_KeyScan();      /* KEY2 切换分屏 */
        MONITOR_Tick();         /* 2s 采集 + 500ms 刷新，非阻塞 */
        LCD_Delay_ms(1);        /* 约 1ms 一个 tick */
    }
#else
    /* ==================== 模式 A：原工程分阶段演示 ==================== */
    uint32_t last_refresh = 0;
#if USE_DHT11
    uint32_t last_dht = 0;
#endif
#if (DEMO_PHASE == 1)
    uint16_t counter = 0;
#endif

#if USE_DHT11
    DHT11_Data_t dht;
    uint8_t dht_ok;
#endif
#if USE_TPAD
    uint8_t tpad_prev = 0, tpad_cur;
    uint32_t tpad_down = 0;
#endif

    /* ---------- 外设初始化 ---------- */
    LED_Init();
    LCD_Init();
    UI_Init();

#if USE_TOUCH
    Touch_Init();
#endif
#if USE_DHT11
    DHT11_Init();
#endif
#if USE_TPAD
    TPAD_Init();       /* 上电时手指请离开电容焊盘，程序会自动标定 */
#endif

    /* ---------- 阶段标题 ---------- */
#if (DEMO_PHASE == 1)
    UI_ShowHeader("PHASE1 LCD BASIC");
    UI_ShowInfo("ABCD 1234", "Fire Navigator", "LCD FSMC OK");
    UI_SetStatus("Hello World");
#elif (DEMO_PHASE == 2)
    UI_ShowHeader("PHASE2 TOUCH TEST");
    UI_ShowInfo("Touch the screen", "XPT2046 ready", "Press back / abort");
    UI_SetStatus("READY");
#elif (DEMO_PHASE == 3)
    UI_ShowHeader("PHASE3 DHT11");
    UI_ShowInfo("DHT11 reading...", "", "");
    UI_SetStatus("READY");
#else
    UI_ShowHeader("PHASE4 SPLIT SCREEN");
    UI_ShowInfo("DHT11 reading...", "", "");
    UI_SetStatus("READY");
#endif

#if (USE_TOUCH || USE_TPAD)
    UI_DrawButtons();
#endif

    /* ---------- 主循环 ---------- */
    while (1) {
        UI_Tick();
        LCD_Delay_ms(1);          /* 约 1ms 一个 tick，供按键防抖计时 */

#if USE_TOUCH
        UI_ProcessTouch();
#endif

#if USE_TPAD
        /* 电容按键：短按 = back，长按(>800ms) = abort */
        tpad_cur = TPAD_IsTouched();
        if (tpad_cur && !tpad_prev) {
            tpad_down = UI_Millis();
        } else if (!tpad_cur && tpad_prev) {
            uint32_t dur = UI_Millis() - tpad_down;
            UI_TriggerEvent(dur > 800 ? BTN_ABORT : BTN_BACK);
        }
        tpad_prev = tpad_cur;
#endif

        /* 每 250ms 刷新信息区一次 */
        if ((UI_Millis() - last_refresh) >= 250) {
            last_refresh = UI_Millis();

#if (DEMO_PHASE == 1)
            /* 阶段1：滚动数字，验证显示稳定 */
            counter++;
            sprintf(s_line1, "ABCD 1234");
            sprintf(s_line2, "Count: %d", counter);
            sprintf(s_line3, "LCD 320x240 OK");
            UI_ShowInfo(s_line1, s_line2, s_line3);

#elif (USE_TOUCH && !USE_DHT11)
            /* 阶段2：显示触摸坐标 */
            if (UI_IsTouching()) {
                sprintf(s_line1, "TOUCH X:%d Y:%d",
                        UI_GetTouchX(), UI_GetTouchY());
                sprintf(s_line2, "Evt:%d", (int)UI_GetLastEvent());
                strcpy(s_line3, "Hold >60ms to click");
                UI_ShowInfo(s_line1, s_line2, s_line3);
            }
#endif
        }

#if USE_DHT11
        /* 每 2 秒读一次 DHT11；abort 后停止轮询 */
        if (!g_ui_abort && ((UI_Millis() - last_dht) >= 2000)) {
            last_dht = UI_Millis();
            dht_ok = DHT11_Read(&dht);
            if (dht_ok) {
                sprintf(s_line1, "TEMP: %d.%d C", dht.temp_int, dht.temp_dec);
                sprintf(s_line2, "HUMI: %d.%d %%", dht.humi_int, dht.humi_dec);
                sprintf(s_line3, "DHT11 on PE6");
            } else {
                strcpy(s_line1, "DHT11 ERROR");
                strcpy(s_line2, "Check PE6 wires");
                strcpy(s_line3, "Retry in 2s");
            }
            UI_ShowInfo(s_line1, s_line2, s_line3);
        }
#endif
    }
#endif /* !USE_MONITOR */
}
