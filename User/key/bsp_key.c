#include "bsp_key.h"

/* event flags set inside the EXTI ISR, consumed by the main loop */
static volatile uint8_t s_key1Event = 0;
static volatile uint8_t s_key2Event = 0;

/**
  * @brief  Short busy-loop delay for key debounce
  * @param  None
  * @retval None
  */
static void KEY_Delay(void)
{
    volatile uint32_t i;
    for (i = 0; i < 5000u; i++)
    {
        /* empty */
    }
}

/**
  * @brief  Configure KEY1 (PA0) and KEY2 (PC13) as floating inputs
  * @param  None
  * @retval None
  */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* enable GPIOA and GPIOC clocks */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* KEY1: PA0 floating input */
    GPIO_InitStructure.GPIO_Pin  = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* KEY2: PC13 floating input */
    GPIO_InitStructure.GPIO_Pin  = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  Configure EXTI lines and NVIC for the two keys
  *         KEY1 (PA0)  -> EXTI0,  rising edge (press = high)
  *         KEY2 (PC13) -> EXTI13, rising edge (press = high)
  * @param  None
  * @retval None
  */
void KEY_EXTI_Config(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* AFIO clock is required for EXTI line mapping */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    /* map GPIO pins to EXTI lines */
    GPIO_EXTILineConfig(KEY1_GPIO_PORTSRC, KEY1_GPIO_PINSRC);
    GPIO_EXTILineConfig(KEY2_GPIO_PORTSRC, KEY2_GPIO_PINSRC);

    /* KEY1: EXTI0, rising edge, interrupt mode */
    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* KEY2: EXTI13, rising edge, interrupt mode (same settings) */
    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* NVIC: EXTI0 (KEY1) */
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* NVIC: EXTI15_10, covers EXTI13 (KEY2) */
    NVIC_InitStructure.NVIC_IRQChannel = KEY2_EXTI_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  Consume the KEY1 press event (clears the flag)
  * @param  None
  * @retval 1 if a new press has occurred, otherwise 0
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
  * @brief  Consume the KEY2 press event (clears the flag)
  * @param  None
  * @retval 1 if a new press has occurred, otherwise 0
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
  * @brief  Initialize keys: GPIO + EXTI (screenshot-style single entry)
  * @param  None
  * @retval None
  */
void KEY_Init(void)
{
    KEY_GPIO_Config();
    KEY_EXTI_Config();
}

/**
  * @brief  Read and clear the KEY1 press event (screenshot-style)
  * @param  None
  * @retval 1 if pressed, otherwise 0
  */
uint8_t KEY_ReadKey1(void)
{
    return KEY1_GetPress();
}

/**
  * @brief  Read and clear the KEY2 press event (screenshot-style)
  * @param  None
  * @retval 1 if pressed, otherwise 0
  */
uint8_t KEY_ReadKey2(void)
{
    return KEY2_GetPress();
}

/**
  * @brief  EXTI0 interrupt handler - KEY1 (PA0)
  * @param  None
  * @retval None
  */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        /* debounce: wait and re-read the pin before accepting the press */
        KEY_Delay();
        if (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            s_key1Event = 1;
        }
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/**
  * @brief  EXTI15_10 interrupt handler - KEY2 (PC13 -> EXTI13)
  * @param  None
  * @retval None
  */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        /* debounce: wait and re-read the pin before accepting the press */
        KEY_Delay();
        if (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            s_key2Event = 1;
        }
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}
