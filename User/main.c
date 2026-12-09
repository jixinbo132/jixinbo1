#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"

/* ==================== timing parameters (ms) ==================== */
#define COLOR_ON_MS        1000u    /* time each color stays on */

/* ==================== SysTick millisecond counter ==================== */
static volatile uint32_t s_u32MS = 0;

void SysTick_Handler(void)
{
    s_u32MS++;
}

static uint32_t TimeNow(void)
{
    return s_u32MS;
}

/* ==================== runtime state ==================== */
static uint8_t  s_ledOn   = 0;     /* 0 = LED cycle off, 1 = LED cycle on */
static uint8_t  s_color   = 0;     /* 0 = red, 1 = green, 2 = blue */
static uint32_t s_colorT0 = 0;     /* timestamp of the current color */
static uint8_t  s_beepOn  = 0;     /* 0 = buzzer off, 1 = buzzer on */

/**
  * @brief  Light one color only: red, green or blue (active low)
  * @param  u8Color: 0 = red, 1 = green, 2 = blue, other = all off
  * @retval None
  */
static void LED_OneColor(uint8_t u8Color)
{
    /* turn all LEDs off first */
    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();

    switch (u8Color)
    {
        case 0:
            LED_R_ON();   /* red   -> PB5 */
            break;
        case 1:
            LED_G_ON();   /* green -> PB0 */
            break;
        case 2:
            LED_B_ON();   /* blue  -> PB1 */
            break;
        default:
            break;
    }
}

/**
  * @brief  Turn the RGB LED cycling on or off
  * @param  None
  * @retval None
  */
static void LED_Toggle(void)
{
    if (s_ledOn)
    {
        s_ledOn = 0;
        LED_OneColor(3);          /* all off */
    }
    else
    {
        s_ledOn = 1;
        s_color = 0;              /* start from red */
        s_colorT0 = TimeNow();
        LED_OneColor(s_color);
    }
}

/**
  * @brief  Keep the RGB LED cycling while it is enabled (non-blocking)
  * @param  None
  * @retval None
  */
static void LED_Refresh(void)
{
    if (!s_ledOn)
    {
        return;
    }

    if ((uint32_t)(TimeNow() - s_colorT0) >= COLOR_ON_MS)
    {
        s_colorT0 = TimeNow();
        s_color++;
        if (s_color > 2)
        {
            s_color = 0;
        }
        LED_OneColor(s_color);
    }
}

/**
  * @brief  Turn the buzzer on or off
  * @param  None
  * @retval None
  */
static void BEEP_Toggle(void)
{
    if (s_beepOn)
    {
        s_beepOn = 0;
        BEEP_OFF();
    }
    else
    {
        s_beepOn = 1;
        BEEP_ON();
    }
}

/**
  * @brief  Main function
  * @param  None
  * @retval None
  */
int main(void)
{
    /* initialize RGB LED pins PB5 / PB0 / PB1 */
    LED_GPIO_Config();

    /* initialize buzzer pin PA8 */
    BEEP_GPIO_Config();

    /* initialize KEY1 (PA0) and KEY2 (PC13) */
    KEY_GPIO_Config();

    /* configure SysTick to interrupt every 1ms (72MHz clock from SystemInit) */
    SysTick_Config(SystemCoreClock / 1000);

    while (1)
    {
        /* KEY1: toggle red/green/blue cycling on/off */
        if (KEY_Scan(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == KEY_ON)
        {
            LED_Toggle();
        }

        /* KEY2: toggle buzzer continuous sound on/off */
        if (KEY_Scan(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == KEY_ON)
        {
            BEEP_Toggle();
        }

        /* refresh the LED color without blocking the key scan */
        LED_Refresh();
    }
}
