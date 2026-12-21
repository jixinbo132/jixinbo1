#ifndef __APP_UI_H
#define __APP_UI_H

#include "stm32f10x.h"
#include "app_config.h"

/* 虚拟按键可能触发的动作 */
typedef enum {
    BTN_NONE = 0,
    BTN_BACK,
    BTN_ABORT
} ButtonID_t;

/* 分屏布局（竖屏 240x320） */
#define UI_TITLE_Y      0
#define UI_TITLE_H      40
#define UI_INFO_Y0      44
#define UI_INFO_Y1      156
#define UI_SEP_Y        160
#define UI_BTN_Y0       190
#define UI_BTN_Y1       250
#define UI_STATUS_Y     284

#define UI_BTN_BACK_X0  15
#define UI_BTN_BACK_X1  110
#define UI_BTN_ABORT_X0 130
#define UI_BTN_ABORT_X1 225

extern volatile uint8_t g_ui_abort;   /* abort 按键置 1，主循环停止 DHT11 轮询 */

void UI_Init(void);
void UI_ShowHeader(const char *title);
void UI_ShowInfo(const char *l1, const char *l2, const char *l3);
void UI_SetStatus(const char *msg);
void UI_DrawButtons(void);
void UI_Tick(void);
uint32_t UI_Millis(void);
void UI_ProcessTouch(void);
void UI_TriggerEvent(ButtonID_t id);   /* 电容按键/实体按键复用同一动作 */
ButtonID_t UI_GetLastEvent(void);
uint16_t UI_GetTouchX(void);
uint16_t UI_GetTouchY(void);
uint8_t  UI_IsTouching(void);

#endif /* __APP_UI_H */
