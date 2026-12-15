#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * Fire "Zhizhe" board keys (active high, external pull-down + RC filter):
 *   KEY1 -> PA0  -> EXTI0      (press = high level)
 *   KEY2 -> PC13 -> EXTI13     (press = high level)
 * Rising edge on the line means the key has been pressed.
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

/* screenshot-style API */
void KEY_Init(void);
uint8_t KEY_ReadKey1(void);
uint8_t KEY_ReadKey2(void);

/* legacy API (kept for compatibility) */
void KEY_GPIO_Config(void);
void KEY_EXTI_Config(void);
uint8_t KEY1_GetPress(void);
uint8_t KEY2_GetPress(void);

#endif /* __BSP_KEY_H */
