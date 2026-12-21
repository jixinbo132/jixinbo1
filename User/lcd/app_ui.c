/**
 * @file    app_ui.c
 * @brief   back / abort 虚拟按键与 XPT2046 触摸处理（适配 FreeRTOS 主工程）
 *
 * 设计要点：
 *  - 时基直接取 FreeRTOS 的 xTaskGetTickCount()，不新增定时器/不占 SysTick
 *  - 本模块只负责"触摸采集 + 按键命中 + 事件/LED 反馈"，不改动屏幕布局，
 *    屏幕绘制统一由 app_monitor 的 Refresh() 负责（Refresh 末尾会重绘按钮）
 *  - 不含任何蜂鸣器提示代码（USE_BEEP 恒为 0）
 */
#include "app_ui.h"
#include "bsp_lcd.h"
#include "gfx.h"
#include "bsp_led.h"
#include "FreeRTOS.h"
#include "task.h"

#if USE_TOUCH
#include "bsp_touch.h"
#endif

volatile uint8_t g_ui_abort = 0;

static volatile ButtonID_t s_last_event = BTN_NONE;

#if USE_TOUCH
static uint8_t   s_pressed = 0;
static uint8_t   s_touching = 0;
static ButtonID_t s_pressed_id = BTN_NONE;
static uint32_t  s_press_start = 0;
static uint16_t  s_touch_x = 0, s_touch_y = 0;
#endif

/* ---------- 时基：复用 FreeRTOS tick ---------- */
uint32_t UI_Millis(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

void UI_Tick(void)
{
    /* FreeRTOS 内核自行维护 tick，无需软件累加 */
}

void UI_Init(void)
{
    g_ui_abort = 0;
    s_last_event = BTN_NONE;
}

void UI_DrawButtons(void)
{
    GFX_DrawButton(UI_BTN_BACK_X0,  UI_BTN_Y0, UI_BTN_BACK_X1,  UI_BTN_Y1,
                   "back", 0);
    GFX_DrawButton(UI_BTN_ABORT_X0, UI_BTN_Y0, UI_BTN_ABORT_X1, UI_BTN_Y1,
                   "abort", 0);
}

#if USE_TOUCH
static ButtonID_t UI_HitTest(uint16_t x, uint16_t y)
{
    if (y >= UI_BTN_Y0 && y <= UI_BTN_Y1) {
        if (x >= UI_BTN_BACK_X0  && x <= UI_BTN_BACK_X1)  return BTN_BACK;
        if (x >= UI_BTN_ABORT_X0 && x <= UI_BTN_ABORT_X1) return BTN_ABORT;
    }
    return BTN_NONE;
}
#endif

static void UI_OnClick(ButtonID_t id)
{
    s_last_event = id;

    if (id == BTN_BACK) {
        /* 回到实时监测分屏，恢复温湿度采集 */
        g_ui_abort = 0;
        LED_G_ON(); LED_R_OFF(); LED_B_OFF();
        LED_G_OFF();               /* 短闪一次绿灯作为无声反馈 */
    } else if (id == BTN_ABORT) {
        /* 暂停温湿度采集与刷新 */
        g_ui_abort = 1;
        LED_R_ON(); LED_G_OFF(); LED_B_OFF();
    }
}

void UI_TriggerEvent(ButtonID_t id)
{
    UI_OnClick(id);
}

void UI_ClearEvent(void)
{
    s_last_event = BTN_NONE;
}

ButtonID_t UI_GetLastEvent(void)
{
    return s_last_event;
}

#if USE_TOUCH
void UI_ProcessTouch(void)
{
    TouchPos_t pos;
    ButtonID_t id = BTN_NONE;
    uint8_t touched;

    touched = Touch_GetPos(&pos);
    s_touching = touched;
    if (touched) {
        s_touch_x = pos.x;
        s_touch_y = pos.y;
        id = UI_HitTest(pos.x, pos.y);
    }

    if (touched && id != BTN_NONE && !s_pressed) {
        /* 按下瞬间：记录按键并着色 */
        s_pressed = 1;
        s_pressed_id = id;
        s_press_start = UI_Millis();
        GFX_DrawButton(UI_BTN_BACK_X0,  UI_BTN_Y0, UI_BTN_BACK_X1,  UI_BTN_Y1,
                       "back",  id == BTN_BACK);
        GFX_DrawButton(UI_BTN_ABORT_X0, UI_BTN_Y0, UI_BTN_ABORT_X1, UI_BTN_Y1,
                       "abort", id == BTN_ABORT);
    } else if (!touched && s_pressed) {
        /* 释放：按住超过 60ms 才算有效点击，防抖 */
        if ((UI_Millis() - s_press_start) >= 60) {
            UI_OnClick(s_pressed_id);
        }
        s_pressed = 0;
        s_pressed_id = BTN_NONE;
        UI_DrawButtons();
    }
}

uint16_t UI_GetTouchX(void)  { return s_touch_x; }
uint16_t UI_GetTouchY(void)  { return s_touch_y; }
uint8_t  UI_IsTouching(void) { return s_touching; }

#else  /* !USE_TOUCH */
void UI_ProcessTouch(void) { }
uint16_t UI_GetTouchX(void)  { return 0; }
uint16_t UI_GetTouchY(void)  { return 0; }
uint8_t  UI_IsTouching(void) { return 0; }
#endif
