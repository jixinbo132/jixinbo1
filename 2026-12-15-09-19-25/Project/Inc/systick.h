#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "stm32f10x.h"

/* 毫秒计时（SysTick 中断累加） */
extern volatile uint32_t g_sys_ms;

void SysTick_Init(void);
void Delay_ms(uint32_t ms);
void Delay_us(uint32_t us);
uint32_t millis(void);

#endif
