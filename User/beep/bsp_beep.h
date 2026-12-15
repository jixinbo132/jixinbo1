#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*
 * Fire "Zhizhe" development board buzzer connection:
 *   PA8 -> transistor driver -> active buzzer BEEP1
 *   PA8 high level turns the buzzer on, low level turns it off.
 */
#define BEEP_GPIO_PORT     GPIOA
#define BEEP_GPIO_CLK      RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN      GPIO_Pin_8

#define BEEP_ON()          GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()         GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

/* screenshot-style API */
void BEEP_Init(void);
void BEEP_Toggle(void);
uint8_t BEEP_GetState(void);

/* legacy API */
void BEEP_GPIO_Config(void);

#endif /* __BSP_BEEP_H */
