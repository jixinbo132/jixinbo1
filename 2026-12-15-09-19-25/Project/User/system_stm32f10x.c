/**
  ******************************************************************************
  * @file    system_stm32f10x.c
  * @brief   STM32F103 系统时钟初始化：外部 8MHz 晶振 -> PLL x9 -> 72MHz
  *          野火指南者板上焊接 8MHz 晶振
  ******************************************************************************
  */
#include "stm32f10x.h"

void SystemInit(void)
{
    /* ---- 背光常亮：复位后第一条语句就把 PD12 配成推挽输出低（低电平点亮）----
       不做任何亮灭控制，一直亮；不依赖 SysTick/FSMC/LCD 初始化。
       GPIO 时钟使能不依赖系统时钟，此时 HSI 已由硬件默认开启，可直接操作。 */
    RCC->APB2ENR |= RCC_APB2ENR_IOPDEN;   /* 使能 GPIOD 时钟 */
    GPIOD->CRH &= ~((uint32_t)0xF << 16); /* 清 PD12 模式位 */
    GPIOD->CRH |=  ((uint32_t)0x3 << 16); /* PD12 通用推挽输出 50MHz */
    GPIOD->BRR  =  (1UL << 12);           /* PD12 输出低 -> 背光常亮 */

    /* 复位 RCC 时钟配置寄存器（仅复位 CFGR 相关位，保留 HSE 旁路设置） */
    RCC->CFGR &= 0xF0FF0000;

    /* 打开内部高速时钟作为临时时钟源 */
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));

    /* Flash 预取 + 2 个等待周期（72MHz 必须） */
    FLASH->ACR |= FLASH_ACR_PRFTBE;
    FLASH->ACR &= ~((uint32_t)0x7);
    FLASH->ACR |= FLASH_ACR_LATENCY_2;

    /* 打开外部高速晶振 HSE */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    /* 配置 AHB/APB 分频：AHB=72M, APB1=36M, APB2=72M；PLL 源=HSE，x9=72M */
    RCC->CFGR &= ~((uint32_t)(0xF << 4) | (0x7 << 8) | (0x7 << 11) |
                   (0x3 << 16) | (0xF << 18));
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1 |
                RCC_CFGR_PLLSRC | RCC_CFGR_PLLMUL9;

    /* 使能 PLL */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* 切换系统时钟到 PLL */
    RCC->CFGR &= ~((uint32_t)0x3);
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & (uint32_t)(0x3 << 2)) != RCC_CFGR_SWS_PLL);
}
