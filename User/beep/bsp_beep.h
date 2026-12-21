#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*
 * 野火“指南者”开发板蜂鸣器连接：
 *   PA8 -> 三极管驱动 -> 有源蜂鸣器 BEEP1
 *   PA8 高电平蜂鸣器响，低电平蜂鸣器灭。
 */
#define BEEP_GPIO_PORT     GPIOA
#define BEEP_GPIO_CLK      RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN      GPIO_Pin_8

#define BEEP_ON()          GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()         GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

/* 截图版接口 */
void BEEP_Init(void);
void BEEP_Toggle(void);
uint8_t BEEP_GetState(void);

/* 旧版兼容接口 */
void BEEP_GPIO_Config(void);

#endif /* __BSP_BEEP_H */
