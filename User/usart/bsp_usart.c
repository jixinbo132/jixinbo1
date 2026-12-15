#include "bsp_usart.h"
#include <stdio.h>

/* redirect printf to USART1: no semihosting, provide _sys_exit */
#pragma import(__use_no_semihosting)

struct __FILE
{
    int handle;
};
FILE __stdout;

void _sys_exit(int x)
{
    x = x;
}

/**
  * @brief  Retarget fputc to USART1 so printf() outputs to the serial port
  */
int fputc(int ch, FILE* f)
{
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(DEBUG_USARTx, (uint8_t)ch);
    return ch;
}

/* one-byte command buffer filled by the RX interrupt */
static volatile uint8_t s_cmdByte = 0;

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
  * @brief  Send one byte on USART1 (blocking until transmit buffer is empty)
  */
void USART_SendByte(USART_TypeDef* pUSARTx, uint8_t data)
{
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(pUSARTx, data);
}

/**
  * @brief  Send a null-terminated string on USART1
  */
void USART_SendString(USART_TypeDef* pUSARTx, char* str)
{
    while (*str != '\0')
    {
        USART_SendByte(pUSARTx, (uint8_t)*str);
        str++;
    }
}

/**
  * @brief  Send a null-terminated string on USART1 (screenshot-style)
  */
void USART1_SendString(char *str)
{
    USART_SendString(DEBUG_USARTx, str);
}

/**
  * @brief  Consume one received command byte (0 = no new command)
  */
uint8_t USART1_GetCommand(void)
{
    uint8_t cmd = s_cmdByte;
    s_cmdByte = 0;
    return cmd;
}

/**
  * @brief  USART1 interrupt handler: echo back each received byte
  *         and buffer it as a command for the main loop
  */
void DEBUG_USART_IRQHandler(void)
{
    uint8_t ch;

    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
    {
        ch = (uint8_t)USART_ReceiveData(DEBUG_USARTx);
        s_cmdByte = ch;
        /* simple feedback: send the byte back to the PC */
        USART_SendData(DEBUG_USARTx, ch);
    }
}
