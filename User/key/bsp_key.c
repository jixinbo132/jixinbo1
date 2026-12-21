#include "bsp_key.h"

/* 由 EXTI 中断置位的事件标志，供任务循环读取 */
static volatile uint8_t s_key1Event = 0;
static volatile uint8_t s_key2Event = 0;

/**
  * @brief  用于按键消抖的短暂忙等延时
  * @param  无
  * @retval 无
  */
static void KEY_Delay(void)
{
    volatile uint32_t i;
    for (i = 0; i < 5000u; i++)
    {
        /* 空循环 */
    }
}

/**
  * @brief  将 KEY1（PA0）和 KEY2（PC13）配置为浮空输入
  * @param  无
  * @retval 无
  */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOA 与 GPIOC 时钟 */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* KEY1：PA0 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* KEY2：PC13 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  为两个按键配置 EXTI 线与 NVIC
  *         KEY1（PA0）  -> EXTI0，上升沿（按下为高）
  *         KEY2（PC13） -> EXTI13，上升沿（按下为高）
  * @param  无
  * @retval 无
  */
void KEY_EXTI_Config(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* EXTI 线映射需要使能 AFIO 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    /* 把 GPIO 引脚映射到 EXTI 线 */
    GPIO_EXTILineConfig(KEY1_GPIO_PORTSRC, KEY1_GPIO_PINSRC);
    GPIO_EXTILineConfig(KEY2_GPIO_PORTSRC, KEY2_GPIO_PINSRC);

    /* KEY1：EXTI0，上升沿，中断模式 */
    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* KEY2：EXTI13，上升沿，中断模式（沿用相同配置） */
    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* NVIC：EXTI0（KEY1） */
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* NVIC：EXTI15_10，包含 EXTI13（KEY2） */
    NVIC_InitStructure.NVIC_IRQChannel = KEY2_EXTI_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  读取并清除 KEY1 按下事件（清除标志）
  * @param  无
  * @retval 1 表示有新按下事件，否则为 0
  */
uint8_t KEY1_GetPress(void)
{
    if (s_key1Event)
    {
        s_key1Event = 0;
        return 1;
    }
    return 0;
}

/**
  * @brief  读取并清除 KEY2 按下事件（清除标志）
  * @param  无
  * @retval 1 表示有新按下事件，否则为 0
  */
uint8_t KEY2_GetPress(void)
{
    if (s_key2Event)
    {
        s_key2Event = 0;
        return 1;
    }
    return 0;
}

/**
  * @brief  按键初始化：GPIO + EXTI（截图版统一入口）
  * @param  无
  * @retval 无
  */
void KEY_Init(void)
{
    KEY_GPIO_Config();
    KEY_EXTI_Config();
}

/**
  * @brief  读取并清除 KEY1 按下事件（截图版接口）
  * @param  无
  * @retval 1 表示已按下，否则为 0
  */
uint8_t KEY_ReadKey1(void)
{
    return KEY1_GetPress();
}

/**
  * @brief  读取并清除 KEY2 按下事件（截图版接口）
  * @param  无
  * @retval 1 表示已按下，否则为 0
  */
uint8_t KEY_ReadKey2(void)
{
    return KEY2_GetPress();
}

/**
  * @brief  EXTI0 中断服务函数 —— KEY1（PA0）
  * @param  无
  * @retval 无
  */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        /* 消抖：等待并重新读取引脚电平后再确认按下 */
        KEY_Delay();
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            s_key1Event = 1;
        }
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/**
  * @brief  EXTI15_10 中断服务函数 —— KEY2（PC13 -> EXTI13）
  * @param  无
  * @retval 无
  */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        /* 消抖：等待并重新读取引脚电平后再确认按下 */
        KEY_Delay();
        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            s_key2Event = 1;
        }
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}
