#include "bsp_beep.h"

static volatile uint8_t s_beepState = 0;   /* 0 = off, 1 = on */

/**
  * @brief  Initialize the buzzer control pin PA8 (off at power-on)
  * @param  None
  * @retval None
  */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_OFF();
    s_beepState = 0;
}

/**
  * @brief  Buzzer init (screenshot-style)
  * @param  None
  * @retval None
  */
void BEEP_Init(void)
{
    BEEP_GPIO_Config();
}

/**
  * @brief  Toggle the buzzer on/off
  * @param  None
  * @retval None
  */
void BEEP_Toggle(void)
{
    if (s_beepState)
    {
        BEEP_OFF();
        s_beepState = 0;
    }
    else
    {
        BEEP_ON();
        s_beepState = 1;
    }
}

/**
  * @brief  Return the buzzer state
  * @param  None
  * @retval 1 on, 0 off
  */
uint8_t BEEP_GetState(void)
{
    return s_beepState;
}
