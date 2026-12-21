/**
 * @file    bsp_tpad.c
 * @brief   板载电容按键（TPAD1，PA0 / TIM2_CH1 输入捕获）
 *
 * 原理：PA0 经 R4(4.7k) 接电容焊盘，对地电容 C6(104)。
 *       先让 PA0 输出低电平放电，再切为浮空输入并启动 TIM2 计数，
 *       测量电容充电到阈值的时间。手指触摸会增大等效电容，充电时间变长。
 */
#include "bsp_tpad.h"
#include "bsp_lcd.h"

static uint16_t s_threshold = 1000;   /* 无触摸基准 * 1.2 */

void TPAD_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);

    /* TIM2：72MHz / 72 = 1MHz，1 tick = 1us */
    TIM_TimeBaseStructure.TIM_Prescaler = 71;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    /* CH1 上升沿捕获，PA0 */
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
    TIM_ICInitStructure.TIM_ICFilter = 0x00;
    TIM_ICInit(TIM2, &TIM_ICInitStructure);

    TIM_Cmd(TIM2, ENABLE);

    /* 上电时请保持手指离开焊盘，自动标定基准 */
    TPAD_Calibrate();
}

uint16_t TPAD_GetChargeTime(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    volatile uint32_t timeout = 0;

    /* 1) 放电：PA0 推挽输出低 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOA, GPIO_Pin_0);
    LCD_Delay_ms(12);

    /* 2) 切为浮空输入，交给 TIM2_CH1 捕获 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 3) 等待上升沿捕获 */
    TIM2->CNT = 0;
    TIM_ClearFlag(TIM2, TIM_FLAG_CC1 | TIM_FLAG_Update);
    while (!(TIM2->SR & TIM_FLAG_CC1)) {
        if (TIM2->SR & TIM_FLAG_Update) break;      /* 超时 */
        if (timeout++ > 3000000UL) break;
    }
    return (uint16_t)TIM2->CCR1;
}

void TPAD_Calibrate(void)
{
    uint8_t i;
    uint32_t sum = 0;
    uint16_t v;

    for (i = 0; i < 10; i++) {
        v = TPAD_GetChargeTime();
        sum += v;
        LCD_Delay_ms(5);
    }
    s_threshold = (uint16_t)((sum / 10) * 12 / 10);   /* 基准 * 1.2 */
}

uint8_t TPAD_IsTouched(void)
{
    return (TPAD_GetChargeTime() > s_threshold) ? 1 : 0;
}
