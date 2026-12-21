#include "bsp_led.h"

#define LED_PHASE_MS   500u   /* 每个阶段持续 500 次节拍（500 毫秒） */
#define LED_PHASE_CNT  6u     /* 红 / 灭 / 绿 / 灭 / 蓝 / 灭 */

/* 红绿蓝循环的运行状态 */
static volatile uint8_t  s_running = 0;
static volatile uint8_t  s_phase   = 0;
static volatile uint32_t s_tickMs  = 0;

/**
  * @brief  点亮 500ms 红/灭/绿/灭/蓝/灭 序列中的某一相
  * @param  phase：0=红 1=灭 2=绿 3=灭 4=蓝 5=灭
  * @retval 无
  */
static void LED_ApplyPhase(uint8_t phase)
{
    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();

    switch (phase)
    {
        case 0: LED_R_ON(); break;
        case 2: LED_G_ON(); break;
        case 4: LED_B_ON(); break;
        default: break;   /* 熄灭相 */
    }
}

/**
  * @brief  初始化 RGB LED 引脚 PB5 / PB0 / PB1（上电全灭）
  * @param  无
  * @retval 无
  */
void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_R_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();
}

/**
  * @brief  LED 模块初始化（截图版接口）
  * @param  无
  * @retval 无
  */
void LED_Init(void)
{
    LED_GPIO_Config();
    s_running = 0;
    s_phase   = 0;
    s_tickMs  = 0;
}

/**
  * @brief  从红色开始启动 500ms 红/灭/绿/灭/蓝/灭 循环
  * @param  无
  * @retval 无
  */
void LED_Start(void)
{
    s_phase  = 0;
    s_tickMs = 0;
    LED_ApplyPhase(s_phase);
    s_running = 1;
}

/**
  * @brief  停止循环并熄灭所有 LED
  * @param  无
  * @retval 无
  */
void LED_Stop(void)
{
    s_running = 0;
    LED_ApplyPhase(6);   /* 全灭 */
}

/**
  * @brief  翻转循环的开启/关闭状态
  * @param  无
  * @retval 无
  */
void LED_ToggleRun(void)
{
    if (s_running)
    {
        LED_Stop();
    }
    else
    {
        LED_Start();
    }
}

/**
  * @brief  返回循环是否正在运行
  * @param  无
  * @retval 1 运行中，0 已停止
  */
uint8_t LED_IsRunning(void)
{
    return s_running;
}

/**
  * @brief  推进 LED 序列，由 SysTick_Handler 每毫秒调用一次；
  *         累计 500 次节拍即为精准的 500 毫秒。
  * @param  无
  * @retval 无
  */
void LED_Tick(void)
{
    if (!s_running)
    {
        return;
    }

    s_tickMs++;
    if (s_tickMs >= LED_PHASE_MS)
    {
        s_tickMs = 0;
        s_phase++;
        if (s_phase >= LED_PHASE_CNT)
        {
            s_phase = 0;
        }
        LED_ApplyPhase(s_phase);
    }
}
