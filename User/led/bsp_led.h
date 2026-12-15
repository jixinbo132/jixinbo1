#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/*
 * Fire "Zhizhe" board RGB LED connection (common anode, active low):
 *   LED_R -> PB5
 *   LED_G -> PB0
 *   LED_B -> PB1
 * low level turns the LED on, high level turns it off.
 */
#define LED_R_GPIO_PORT    GPIOB
#define LED_R_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED_R_GPIO_PIN     GPIO_Pin_5

#define LED_G_GPIO_PORT    GPIOB
#define LED_G_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED_G_GPIO_PIN     GPIO_Pin_0

#define LED_B_GPIO_PORT    GPIOB
#define LED_B_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED_B_GPIO_PIN     GPIO_Pin_1

/* active low: ResetBits = ON, SetBits = OFF */
#define LED_R_ON()         GPIO_ResetBits(LED_R_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_R_OFF()        GPIO_SetBits(LED_R_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_G_ON()         GPIO_ResetBits(LED_G_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_G_OFF()        GPIO_SetBits(LED_G_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_B_ON()         GPIO_ResetBits(LED_B_GPIO_PORT, LED_B_GPIO_PIN)
#define LED_B_OFF()        GPIO_SetBits(LED_B_GPIO_PORT, LED_B_GPIO_PIN)

/* screenshot-style API: 500ms R/off/G/off/B/off cycling */
void LED_Init(void);
void LED_ToggleRun(void);
uint8_t LED_IsRunning(void);
void LED_Start(void);
void LED_Stop(void);
void LED_Tick(void);

/* legacy API */
void LED_GPIO_Config(void);

#endif /* __BSP_LED_H */
