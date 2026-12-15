#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_usart.h"

/* ==================== SysTick 1ms time base ==================== */
/* SystemCoreClock = 72MHz, reload = 72000-1 -> one interrupt every 1ms.
   LED_Tick() advances the precise 500ms R/off/G/off/B/off sequence. */
void SysTick_Handler(void)
{
    LED_Tick();
}

/**
  * @brief  Main - USART1 char commands control LED and buzzer.
  *         Send a single char from the serial terminal:
  *           '1' : LED on  (red / green / blue cycling every 500ms)
  *           '2' : LED off (all RGB LEDs off)
  *           '3' : buzzer on
  *           '4' : buzzer off
  *         Every received char is echoed back by the USART RX interrupt.
  *         All serial tx/rx uses char only (no printf, no strings).
  */
int main(void)
{
    char cmd;

    /* init RGB LED (PB5/PB0/PB1), buzzer (PA8) and USART1 (PA9/PA10) */
    LED_Init();
    BEEP_Init();
    USART1_Init(USART1_BAUDRATE);

    /* 1ms SysTick time base for the 500ms LED sequence */
    SysTick_Config(SystemCoreClock / 1000);

    while (1)
    {
        cmd = USART1_GetCommand();   /* 0 = no new command */
        if (cmd == 0)
        {
            continue;
        }

        switch (cmd)
        {
            case '1':
                LED_Start();    /* LED on: R/G/B cycling every 500ms */
                break;

            case '2':
                LED_Stop();     /* LED off: all RGB LEDs off */
                break;

            case '3':
                BEEP_ON();      /* buzzer on (PA8 high) */
                break;

            case '4':
                BEEP_OFF();     /* buzzer off (PA8 low) */
                break;

            default:
                break;          /* ignore unknown chars */
        }
    }
}
