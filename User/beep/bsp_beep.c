#include "bsp_beep.h"

static volatile uint8_t s_beepState = 0;   /* 0 = 灭，1 = 响 */

/**
  * @brief  初始化蜂鸣器控制引脚 PA8（上电关闭）
  * @param  无
  * @retval 无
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
  * @brief  蜂鸣器初始化（截图版接口）
  * @param  无
  * @retval 无
  */
void BEEP_Init(void)
{
    BEEP_GPIO_Config();
}

/**
  * @brief  翻转蜂鸣器的响/灭状态
  * @param  无
  * @retval 无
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
  * @brief  返回蜂鸣器状态
  * @param  无
  * @retval 1 响，0 灭
  */
uint8_t BEEP_GetState(void)
{
    return s_beepState;
}
