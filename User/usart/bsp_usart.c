#include "bsp_usart.h"

/* receive state written by IRQ, read by main loop */
static volatile uint8_t s_rxFlag = 0;
static volatile char    s_rxChar = 0;

/**
  * @brief  Configure USART1: 115200 8N1, PA9=TX, PA10=RX, RXNE interrupt
  * @param  None
  * @retval None
  */
void USART_Config(void)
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

    /* USART parameters: 115200, 8 data bits, 1 stop bit, no parity, no flow control */
    USART_InitStructure.USART_BaudRate = DEBUG_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USARTx, &USART_InitStructure);

    /* NVIC for USART1 receive interrupt */
    NVIC_InitStructure.NVIC_IRQChannel = DEBUG_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);
    USART_Cmd(DEBUG_USARTx, ENABLE);
}

/**
  * @brief  Send one byte on USART1 (blocking until transmit buffer is empty)
  * @param  pUSARTx: USART peripheral
  * @param  data: byte to send
  * @retval None
  */
void USART_SendByte(USART_TypeDef* pUSARTx, uint8_t data)
{
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(pUSARTx, data);
}

/**
  * @brief  Return whether a new char has been received (not consumed)
  * @param  None
  * @retval 1 = a char is waiting, 0 = nothing received
  */
uint8_t USART_GetRxFlag(void)
{
    return s_rxFlag;
}

/**
  * @brief  Read the received char and clear the flag
  * @param  None
  * @retval the received char
  */
char USART_GetRxChar(void)
{
    s_rxFlag = 0;
    return s_rxChar;
}

/**
  * @brief  USART1 interrupt handler: store received char and set flag.
  *         Echo is performed in the main loop, not here.
  * @param  None
  * @retval None
  */
void DEBUG_USART_IRQHandler(void)
{
    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
    {
        s_rxChar = (char)USART_ReceiveData(DEBUG_USARTx);
        s_rxFlag = 1;
    }
}
