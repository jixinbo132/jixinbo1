/**
 * @file    app_ui.c
 * @brief   虚拟按键（back / abort）与分屏界面逻辑
 */
#include "app_ui.h"
#include "bsp_lcd.h"
#include "gfx.h"
#include "bsp_led.h"

#if USE_TOUCH
#include "bsp_touch.h"
#endif

#include <string.h>

volatile uint8_t g_ui_abort = 0;

static volatile uint32_t s_ms = 0;
static ButtonID_t s_last_event = BTN_NONE;

#if USE_TOUCH
static uint8_t  s_pressed = 0;
static uint8_t  s_touching = 0;
static ButtonID_t s_pressed_id = BTN_NONE;
static uint32_t s_press_start = 0;
static uint16_t s_touch_x = 0, s_touch_y = 0;
#endif

void UI_Tick(void)
{
    s_ms++;
}

uint32_t UI_Millis(void)
{
    return s_ms;
}

void UI_Init(void)
{
    s_ms = 0;
    g_ui_abort = 0;
    s_last_event = BTN_NONE;
}

void UI_ShowHeader(const char *title)
{
    LCD_FillRect(0, UI_TITLE_Y, LCD_WIDTH - 1, UI_TITLE_H, LCD_COLOR_DARK);
    LCD_DrawLine(0, UI_TITLE_H, LCD_WIDTH - 1, UI_TITLE_H, LCD_COLOR_CYAN);
    if (title) {
        GFX_ShowString(8, UI_TITLE_Y + 12, title,
                       LCD_COLOR_WHITE, LCD_COLOR_DARK, 2);
    }
}

void UI_ShowInfo(const char *l1, const char *l2, const char *l3)
{
    uint16_t y = UI_INFO_Y0;

    LCD_FillRect(0, UI_INFO_Y0, LCD_WIDTH - 1, UI_INFO_Y1, LCD_COLOR_BLACK);
    if (l1) { GFX_ShowString(8, y, l1, LCD_COLOR_GREEN, LCD_COLOR_BLACK, 2); y = (uint16_t)(y + 24); }
    if (l2) { GFX_ShowString(8, y, l2, LCD_COLOR_WHITE, LCD_COLOR_BLACK, 2); y = (uint16_t)(y + 24); }
    if (l3) { GFX_ShowString(8, y, l3, LCD_COLOR_YELLOW, LCD_COLOR_BLACK, 2); }

#if USE_SPLIT
    LCD_DrawLine(0, UI_SEP_Y, LCD_WIDTH - 1, UI_SEP_Y, LCD_COLOR_GRAY);
#endif
}

void UI_SetStatus(const char *msg)
{
    LCD_FillRect(0, UI_STATUS_Y, LCD_WIDTH - 1, LCD_HEIGHT - 1, LCD_COLOR_DARK);
    if (msg) {
        GFX_ShowString(8, UI_STATUS_Y + 10, msg,
                       LCD_COLOR_WHITE, LCD_COLOR_DARK, 2);
    }
}

void UI_DrawButtons(void)
{
    GFX_DrawButton(UI_BTN_BACK_X0, UI_BTN_Y0, UI_BTN_BACK_X1, UI_BTN_Y1,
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

static void UI_OnClick(ButtonID_t id);

void UI_TriggerEvent(ButtonID_t id)
{
    UI_OnClick(id);
}

static void UI_OnClick(ButtonID_t id)
{
    s_last_event = id;

    if (id == BTN_BACK) {
        /* 返回主界面：清空信息区，恢复 DHT11 轮询 */
        g_ui_abort = 0;
#if !USE_DHT11
        UI_ShowInfo("READY", "Touch back / abort", "");
#endif
        UI_SetStatus("BACK: back to main");
        LED_G_ON(); LED_R_OFF(); LED_B_OFF();
#if USE_BEEP
        LED_Beep(40);
#endif
        LED_G_OFF();
    } else if (id == BTN_ABORT) {
        /* 中止：停止 DHT11 轮询并点亮红色LED */
        g_ui_abort = 1;
#if !USE_DHT11
        UI_ShowInfo("ABORTED", "DHT11 stopped", "Back to resume");
#endif
        UI_SetStatus("ABORT: stopped");
        LED_R_ON(); LED_G_OFF(); LED_B_OFF();
#if USE_BEEP
        LED_Beep(80);
#endif
    }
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
        GFX_DrawButton(UI_BTN_BACK_X0, UI_BTN_Y0, UI_BTN_BACK_X1, UI_BTN_Y1,
                       "back", id == BTN_BACK);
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

uint16_t UI_GetTouchX(void) { return s_touch_x; }
uint16_t UI_GetTouchY(void) { return s_touch_y; }
uint8_t  UI_IsTouching(void) { return s_touching; }

#else  /* !USE_TOUCH —— 阶段1 用实体按键模拟点击，便于验证动作逻辑 */
void UI_ProcessTouch(void)
{
    /* 阶段1 不使能触摸，保留空实现 */
}
uint16_t UI_GetTouchX(void) { return 0; }
uint16_t UI_GetTouchY(void) { return 0; }
uint8_t  UI_IsTouching(void) { return 0; }
#endif

ButtonID_t UI_GetLastEvent(void)
{
    return s_last_event;
}
