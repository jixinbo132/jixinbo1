#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火“指南者”开发板按键（高电平有效，外部下拉 + RC 滤波）：
 *   KEY1 -> PA0  -> EXTI0      （按下为高电平）
 *   KEY2 -> PC13 -> EXTI13     （按下为高电平）
 * 线上出现上升沿表示按键被按下。
 */
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0
#define KEY1_GPIO_PORTSRC   GPIO_PortSourceGPIOA
#define KEY1_GPIO_PINSRC    GPIO_PinSource0
#define KEY1_EXTI_LINE      EXTI_Line0
#define KEY1_EXTI_IRQn      EXTI0_IRQn

#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13
#define KEY2_GPIO_PORTSRC   GPIO_PortSourceGPIOC
#define KEY2_GPIO_PINSRC    GPIO_PinSource13
#define KEY2_EXTI_LINE      EXTI_Line13
#define KEY2_EXTI_IRQn      EXTI15_10_IRQn

#define KEY_ON              1
#define KEY_OFF             0

/* 截图版接口 */
void KEY_Init(void);
uint8_t KEY_ReadKey1(void);
uint8_t KEY_ReadKey2(void);

/* 旧版兼容接口 */
void KEY_GPIO_Config(void);
void KEY_EXTI_Config(void);
uint8_t KEY1_GetPress(void);
uint8_t KEY2_GetPress(void);

#endif /* __BSP_KEY_H */
