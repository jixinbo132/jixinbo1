/**
 * @file    bsp_led.c
 * @brief   板载 RGB LED 与蜂鸣器（用于按键反馈）
 */
#include "bsp_led.h"
#include "bsp_lcd.h"

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = LED_R_PIN | LED_G_PIN | LED_B_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = BEEP_PIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    LED_R_OFF(); LED_G_OFF(); LED_B_OFF(); BEEP_OFF();
}

void LED_Beep(uint16_t ms)
{
    BEEP_ON();
    LCD_Delay_ms(ms);
    BEEP_OFF();
}
