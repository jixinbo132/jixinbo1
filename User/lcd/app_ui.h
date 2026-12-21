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

/* ---- 底部虚拟按键区（避开 0~34 标题栏与 208~250 状态栏） ---- */
#define UI_BTN_Y0       255
#define UI_BTN_Y1       305

#define UI_BTN_BACK_X0  15
#define UI_BTN_BACK_X1  110
#define UI_BTN_ABORT_X0 130
#define UI_BTN_ABORT_X1 225

#define UI_TITLE_Y      0
#define UI_TITLE_H      34
#define UI_STATUS_Y     208

/* abort 置 1 时由主界面暂停温湿度采集/刷新，back 清零 */
extern volatile uint8_t g_ui_abort;

void UI_Init(void);
void UI_DrawButtons(void);
void UI_ProcessTouch(void);
void UI_ClearEvent(void);
ButtonID_t UI_GetLastEvent(void);
uint32_t UI_Millis(void);
void UI_Tick(void);                    /* 兼容接口，FreeRTOS 版为空 */

/* 拓展/调试接口 */
void UI_TriggerEvent(ButtonID_t id);
uint16_t UI_GetTouchX(void);
uint16_t UI_GetTouchY(void);
uint8_t  UI_IsTouching(void);

#endif /* __APP_UI_H */
