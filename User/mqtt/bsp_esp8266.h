#ifndef __BSP_ESP8266_H
#define __BSP_ESP8266_H

#include "stm32f10x.h"

/* USART3 中断接收的环形缓冲：中断写、任务读，单生产者单消费者 */
void     ESP8266_Init(void);
void     ESP8266_RxFlush(void);
uint16_t ESP8266_RxAvailable(void);
uint8_t  ESP8266_RxPop(void);
void     ESP8266_SendRaw(const uint8_t *buf, uint16_t len);
void     ESP8266_SendStr(const char *str);

/* AT 指令：发送 cmd 并等待 expect 出现；出现 alt（如 ERROR）或超时返回 0 */
uint8_t  ESP8266_AT(const char *cmd, const char *expect,
                     const char *alt, uint32_t timeoutMs);

/* 连 WiFi 并进入透传模式，返回 1 表示可以收发裸 TCP 字节流 */
uint8_t  ESP8266_ConnectWiFi(void);
uint8_t  ESP8266_ConnectTCP(const char *host, uint16_t port);
void     ESP8266_CloseLink(void);

#endif /* __BSP_ESP8266_H */
