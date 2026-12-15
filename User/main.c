#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"

/* SysTick millisecond handler: drives the LED 500ms sequence */
void SysTick_Handler(void)
{
    LED_Tick();
}

/**
  * @brief  Main function - key control + serial commands with USART feedback
  */
int main(void)
{
    uint8_t cmd;

    /* configure interrupt priority grouping: 2 bits preemption + 2 bits sub
       (configured once globally) */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* configure SysTick as a 1ms interrupt, the time base for precise 500ms
       timing. At 72MHz the reload value is 72000-1, one interrupt per 1ms;
       the LED module counts 500 ticks as exactly 500ms. */
    SysTick_Config(SystemCoreClock / 1000);

    /* initialize all modules */
    KEY_Init();
    LED_Init();
    BEEP_Init();
    USART1_Init(USART1_BAUDRATE);

    USART1_SendString("\r\n====== Fire Guide Board Ready ======\r\n"
                      "K1: LED(500ms R/off/G/off/B/off)  K2: BEEP\r\n"
                      "Serial: 1=LED ON 2=LED OFF 3=BEEP ON 4=BEEP OFF  ?=help\r\n");

    while (1)
    {
        /* 1. keys set event flags in the EXTI ISR, no polling needed here */

        /* 2. trigger actions on key events and report status over serial */
        if (KEY_ReadKey1() != 0U)
        {
            LED_ToggleRun();
            USART1_SendString(LED_IsRunning() ? "[KEY1] LED: RUN\r\n"
                                              : "[KEY1] LED: OFF\r\n");
        }

        if (KEY_ReadKey2() != 0U)
        {
            BEEP_Toggle();
            USART1_SendString(BEEP_GetState() ? "[KEY2] BEEP: ON\r\n"
                                              : "[KEY2] BEEP: OFF\r\n");
        }

        /* 3. process serial commands */
        cmd = USART1_GetCommand();
        if (cmd != 0U)
        {
            switch (cmd)
            {
                case '1':
                    LED_Start();
                    USART1_SendString("[CMD] LED: RUN\r\n");
                    break;
                case '2':
                    LED_Stop();
                    USART1_SendString("[CMD] LED: OFF\r\n");
                    break;
                case '3':
                    if (BEEP_GetState() == 0U)
                    {
                        BEEP_Toggle();
                    }
                    USART1_SendString("[CMD] BEEP: ON\r\n");
                    break;
                case '4':
                    if (BEEP_GetState() != 0U)
                    {
                        BEEP_Toggle();
                    }
                    USART1_SendString("[CMD] BEEP: OFF\r\n");
                    break;
                case '?':
                    USART1_SendString("Help: 1=LED ON 2=LED OFF 3=BEEP ON 4=BEEP OFF\r\n");
                    break;
                default:
                    break;
            }
        }
    }
}
