#include "stm32f10x.h"
#include "bsp_usart.h"

/**
  * @brief  Main function - USART1 char feedback (echo) demo
  *         Every char received on USART1 is sent back unchanged.
  *         Hardware: USART1, PA9=TX, PA10=RX, 115200 8N1 (on-board CH340G).
  * @param  None
  * @retval None
  */
int main(void)
{
    char ch;

    /* initialize USART1: 115200 8N1, PA9=TX, PA10=RX, RXNE interrupt */
    USART_Config();

    while (1)
    {
        /* char feedback: receive one char -> send the same char back */
        if (USART_GetRxFlag())
        {
            ch = USART_GetRxChar();
            USART_SendByte(DEBUG_USARTx, (uint8_t)ch);
        }
    }
}
