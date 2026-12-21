#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* 指南者按键：KEY1=PA0, KEY2=PC13，按下为低电平 */
#define KEY1_PORT   GPIOA
#define KEY1_PIN    0
#define KEY1_RCC    RCC_APB2ENR_IOPAEN
#define KEY1_READ() ((KEY1_PORT->IDR >> KEY1_PIN) & 0x01)

#define KEY2_PORT   GPIOC
#define KEY2_PIN    13
#define KEY2_RCC    RCC_APB2ENR_IOPCEN
#define KEY2_READ() ((KEY2_PORT->IDR >> KEY2_PIN) & 0x01)

#define KEY_NONE  0
#define KEY_1     1
#define KEY_2     2

void     KEY_Init(void);
uint8_t  KEY_Scan(void);   /* 返回 KEY_1/KEY_2/KEY_NONE，带消抖与松手检测 */

#endif
