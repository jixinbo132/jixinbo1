#include "bsp_usart.h"

/* char-only command buffer filled by the RX interrupt */
static volatile char s_cmdByte = 0;

/**
  * @brief  Configure USART1: PA9=TX, PA10=RX, RXNE interrupt
  * @param  baudRate: baud rate (e.g. USART1_BAUDRATE)
  * @retval None
  */
void USART1_Init(uint32_t baudRate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* enable GPIOA and USART1 clocks */
    DEBUG_USART_GPIO_APBxClkCmd(DEBUG_USART_GPIO_CLK, ENABLE);
    DEBUG_USART_APBxClkCmd(DEBUG_USART_CLK, ENABLE);

    /* PA9: alternate-function push-pull (TX) */
    GPIO_InitStructure.GPIO_Pin = DEBUG_USART_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStructure);

    /* PA10: floating input (RX) */
    GPIO_InitStructure.GPIO_Pin = DEBUG_USART_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStructure);

    /* USART parameters: 8 data bits, 1 stop bit, no parity, no flow control */
    USART_InitStructure.USART_BaudRate = baudRate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USARTx, &USART_InitStructure);

    /* NVIC for USART1 receive interrupt: lower priority than key EXTI (0/0) */
    NVIC_InitStructure.NVIC_IRQChannel = DEBUG_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);
    USART_Cmd(DEBUG_USARTx, ENABLE);

    s_cmdByte = 0;
}

/**
  * @brief  USART init with the default baud rate (legacy wrapper)
  */
void USART_Config(void)
{
    USART1_Init(DEBUG_USART_BAUDRATE);
}

/**
  * @brief  Send one char on USART1 (blocking until transmit buffer is empty)
  */
void USART_SendByte(USART_TypeDef* pUSARTx, char data)
{
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(pUSARTx, data);
}

/**
  * @brief  Consume one received command char (0 = no new command)
  */
char USART1_GetCommand(void)
{
    char cmd = s_cmdByte;
    s_cmdByte = 0;
    return cmd;
}

/**
  * @brief  USART1 interrupt handler: echo back each received char
  *         and buffer it as a command for the main loop
  */
void DEBUG_USART_IRQHandler(void)
{
    char ch;

    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
    {
        ch = (char)USART_ReceiveData(DEBUG_USARTx);
        s_cmdByte = ch;
        /* char-only feedback: send the same char back to the PC */
        USART_SendData(DEBUG_USARTx, ch);
    }
}
