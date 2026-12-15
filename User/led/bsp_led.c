#include "bsp_led.h"

#define LED_PHASE_MS   500u   /* each phase lasts 500 ticks (500 ms) */
#define LED_PHASE_CNT  6u     /* R / off / G / off / B / off */

/* runtime state of the RGB cycling */
static volatile uint8_t  s_running = 0;
static volatile uint8_t  s_phase   = 0;
static volatile uint32_t s_tickMs  = 0;

/**
  * @brief  Light one phase of the 500ms R/off/G/off/B/off sequence
  * @param  phase: 0=R 1=off 2=G 3=off 4=B 5=off
  * @retval None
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
        default: break;   /* off phase */
    }
}

/**
  * @brief  Initialize the RGB LED pins PB5 / PB0 / PB1 (all off at power-on)
  * @param  None
  * @retval None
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
  * @brief  LED module init (screenshot-style)
  * @param  None
  * @retval None
  */
void LED_Init(void)
{
    LED_GPIO_Config();
    s_running = 0;
    s_phase   = 0;
    s_tickMs  = 0;
}

/**
  * @brief  Start the 500ms R/off/G/off/B/off cycling from red
  * @param  None
  * @retval None
  */
void LED_Start(void)
{
    s_phase  = 0;
    s_tickMs = 0;
    LED_ApplyPhase(s_phase);
    s_running = 1;
}

/**
  * @brief  Stop cycling and turn all LEDs off
  * @param  None
  * @retval None
  */
void LED_Stop(void)
{
    s_running = 0;
    LED_ApplyPhase(6);   /* all off */
}

/**
  * @brief  Toggle the cycling on/off
  * @param  None
  * @retval None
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
  * @brief  Return whether the cycling is running
  * @param  None
  * @retval 1 running, 0 stopped
  */
uint8_t LED_IsRunning(void)
{
    return s_running;
}

/**
  * @brief  Advance the LED sequence; call this once per millisecond
  *         from SysTick_Handler.  500 ticks = precise 500 ms.
  * @param  None
  * @retval None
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
