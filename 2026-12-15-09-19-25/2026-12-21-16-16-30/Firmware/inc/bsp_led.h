#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* 原理图中 RGB LED 为共阳，低电平点亮 */
#define LED_R_PORT  GPIOB
#define LED_R_PIN   GPIO_Pin_5
#define LED_G_PORT  GPIOB
#define LED_G_PIN   GPIO_Pin_0
#define LED_B_PORT  GPIOB
#define LED_B_PIN   GPIO_Pin_1
#define BEEP_PORT   GPIOA
#define BEEP_PIN    GPIO_Pin_8

#define LED_R_ON()  GPIO_ResetBits(LED_R_PORT, LED_R_PIN)
#define LED_R_OFF() GPIO_SetBits(LED_R_PORT, LED_R_PIN)
#define LED_G_ON()  GPIO_ResetBits(LED_G_PORT, LED_G_PIN)
#define LED_G_OFF() GPIO_SetBits(LED_G_PORT, LED_G_PIN)
#define LED_B_ON()  GPIO_ResetBits(LED_B_PORT, LED_B_PIN)
#define LED_B_OFF() GPIO_SetBits(LED_B_PORT, LED_B_PIN)
#define BEEP_ON()   GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
#define BEEP_OFF()  GPIO_SetBits(BEEP_PORT, BEEP_PIN)

void LED_Init(void);
void LED_Beep(uint16_t ms);

#endif /* __BSP_LED_H */
