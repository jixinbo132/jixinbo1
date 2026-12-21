#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/* USART1 连接到板载 CH340G USB 转串口芯片 */
#define DEBUG_USARTx                  USART1
#define USART1_BAUDRATE               115200
#define DEBUG_USART_CLK               RCC_APB2Periph_USART1
#define DEBUG_USART_APBxClkCmd        RCC_APB2PeriphClockCmd
#define DEBUG_USART_BAUDRATE          115200

#define DEBUG_USART_GPIO_CLK          (RCC_APB2Periph_GPIOA)
#define DEBUG_USART_GPIO_APBxClkCmd   RCC_APB2PeriphClockCmd

#define DEBUG_USART_TX_GPIO_PORT      GPIOA
#define DEBUG_USART_TX_GPIO_PIN       GPIO_Pin_9    /* PA9 = TX */
#define DEBUG_USART_RX_GPIO_PORT      GPIOA
#define DEBUG_USART_RX_GPIO_PIN       GPIO_Pin_10   /* PA10 = RX */

#define DEBUG_USART_IRQ               USART1_IRQn
#define DEBUG_USART_IRQHandler        USART1_IRQHandler

/* 仅支持 char 的接口：不使用 printf，也不发送字符串 */
void USART1_Init(uint32_t baudRate);
char USART1_GetCommand(void);

/* 旧版兼容接口 */
void USART_Config(void);
void USART_SendByte(USART_TypeDef* pUSARTx, char data);

#endif /* __BSP_USART_H */
