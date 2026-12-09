#include "bsp_led.h"

/**
  * @brief  Initialize the RGB LED pins PB5 / PB0 / PB1 (push-pull output, all off)
  * @param  None
  * @retval None
  */
void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* enable GPIOB clock */
    RCC_APB2PeriphClockCmd(LED_R_GPIO_CLK, ENABLE);

    /* PB5, PB0, PB1 push-pull output, 50MHz */
    GPIO_InitStructure.GPIO_Pin   = LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* active low: keep all LEDs off at power-on */
    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();
}
