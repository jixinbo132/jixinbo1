#ifndef __BSP_TPAD_H
#define __BSP_TPAD_H

#include "stm32f10x.h"

/* 板载电容按键 TPAD1 / WF-PAD：PA0（TIM2_CH1 输入捕获测 RC 充电时间） */
void     TPAD_Init(void);
void     TPAD_Calibrate(void);
uint16_t TPAD_GetChargeTime(void);
uint8_t  TPAD_IsTouched(void);

#endif /* __BSP_TPAD_H */
