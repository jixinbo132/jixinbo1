#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/*
 * 野火“指南者”开发板 RGB LED 连接（共阳极，低电平点亮）：
 *   LED_R -> PB5
 *   LED_G -> PB0
 *   LED_B -> PB1
 * 低电平点亮，高电平熄灭。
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

/* 低电平有效：ResetBits 为亮，SetBits 为灭 */
#define LED_R_ON()         GPIO_ResetBits(LED_R_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_R_OFF()        GPIO_SetBits(LED_R_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_G_ON()         GPIO_ResetBits(LED_G_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_G_OFF()        GPIO_SetBits(LED_G_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_B_ON()         GPIO_ResetBits(LED_B_GPIO_PORT, LED_B_GPIO_PIN)
#define LED_B_OFF()        GPIO_SetBits(LED_B_GPIO_PORT, LED_B_GPIO_PIN)

/* 截图版接口：500ms 红/灭/绿/灭/蓝/灭 循环 */
void LED_Init(void);
void LED_ToggleRun(void);
uint8_t LED_IsRunning(void);
void LED_Start(void);
void LED_Stop(void);
void LED_Tick(void);

/* 旧版兼容接口 */
void LED_GPIO_Config(void);

#endif /* __BSP_LED_H */
