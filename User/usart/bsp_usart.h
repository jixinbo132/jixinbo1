#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/* USART1 is connected to the on-board CH340G USB-serial converter */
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

/* screenshot-style API */
void USART1_Init(uint32_t baudRate);
void USART1_SendString(char *str);
uint8_t USART1_GetCommand(void);

/* legacy API */
void USART_Config(void);
void USART_SendByte(USART_TypeDef* pUSARTx, uint8_t data);
void USART_SendString(USART_TypeDef* pUSARTx, char* str);

#endif /* __BSP_USART_H */
