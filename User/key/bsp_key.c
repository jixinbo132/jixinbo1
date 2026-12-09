#include "bsp_key.h"

static uint8_t s_key1Pressed = 0;
static uint8_t s_key2Pressed = 0;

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
  * @brief  Detect one fresh key press (rising edge, returns KEY_ON only once per press)
  * @param  GPIOx: key port
  * @param  GPIO_Pin: key pin
  * @retval KEY_ON if a new press is detected, otherwise KEY_OFF
  */
uint8_t KEY_Scan(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    uint8_t *pressed;

    if (GPIOx == KEY1_GPIO_PORT && GPIO_Pin == KEY1_GPIO_PIN)
    {
        pressed = &s_key1Pressed;
    }
    else
    {
        pressed = &s_key2Pressed;
    }

    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
    {
        if (*pressed == 0)
        {
            /* simple debounce: read the pin again before accepting the press */
            if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_ON)
            {
                *pressed = 1;
                return KEY_ON;
            }
        }
    }
    else
    {
        /* key released, ready for the next press */
        *pressed = 0;
    }

    return KEY_OFF;
}
