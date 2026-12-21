/**
  ******************************************************************************
  * @file    systick.c
  * @brief   SysTick 精准时基：1ms 中断 + 微秒延时（DHT11 单总线时序需要）
  ******************************************************************************
  */
#include "systick.h"

volatile uint32_t g_sys_ms = 0;

/** SysTick 初始化：72MHz / 72000 = 1ms 一次中断 */
void SysTick_Init(void)
{
    SysTick->LOAD = (SystemCoreClock / 1000) - 1;   /* 71999 */
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE | SysTick_CTRL_TICKINT | SysTick_CTRL_ENABLE;
}

/** 毫秒延时（基于中断累加计数） */
void Delay_ms(uint32_t ms)
{
    uint32_t start = g_sys_ms;
    while ((g_sys_ms - start) < ms);
}

/**
  * @brief  微秒延时：直接读 SysTick->VAL 计算经过的内核周期，不依赖中断
  *         72MHz 下 1us = 72 个周期，精度 ±1us，满足 DHT11 时序要求
  */
void Delay_us(uint32_t us)
{
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);  /* 72 * us */
    uint32_t last = SysTick->VAL;
    uint32_t elapsed = 0;
    uint32_t reload = SysTick->LOAD;

    while (elapsed < ticks) {
        uint32_t now = SysTick->VAL;
        if (now <= last) {
            elapsed += (last - now);
        } else {
            /* 期间发生了 1ms 重载 */
            elapsed += (reload + 1 - now + last);
        }
        last = now;
    }
}

uint32_t millis(void)
{
    return g_sys_ms;
}

/** SysTick 中断服务函数：1ms 累加 */
void SysTick_Handler(void)
{
    g_sys_ms++;
}
