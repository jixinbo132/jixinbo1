#include "bsp_beep.h"

/**
  * @brief  Initialize the buzzer control pin PA8 (push-pull output, off by default)
  * @param  None
  * @retval None
  */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* enable GPIOA clock */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    /* PA8 push-pull output, 50MHz */
    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* keep the buzzer off at power-on */
    BEEP_OFF();
}
