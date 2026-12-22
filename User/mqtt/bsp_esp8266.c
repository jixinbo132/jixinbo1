#include "bsp_esp8266.h"
#include "mqtt_config.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

/* 板载 ESP8266 控制脚：PB8=CH_PD(EN)，PB9=RST，均高电平有效 */
#define WIFI_EN_PORT        GPIOB
#define WIFI_EN_PIN         GPIO_Pin_8
#define WIFI_RST_PORT       GPIOB
#define WIFI_RST_PIN        GPIO_Pin_9

#define RX_MASK             (ESP8266_RX_BUF_SIZE - 1)

/* 中断写 s_rxHead，任务读 s_rxTail；两者 volatile，16 位访问在 M3 上是原子的 */
static volatile uint8_t  s_rxBuf[ESP8266_RX_BUF_SIZE];
static volatile uint16_t s_rxHead = 0;
static volatile uint16_t s_rxTail = 0;
static volatile uint8_t  s_linkUp = 0;

void USART3_IRQHandler(void)
{
    uint16_t next;

    if (USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
    {
        uint8_t d = (uint8_t)USART_ReceiveData(USART3);
        next = (uint16_t)((s_rxHead + 1u) & RX_MASK);
        if (next != s_rxTail)          /* 缓冲满则丢弃新字节 */
        {
            s_rxBuf[s_rxHead] = d;
            s_rxHead = next;
        }
    }
}

void ESP8266_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    /* PB10=USART3_TX 复用推挽，PB11=USART3_RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 先拉高 EN 与 RST，让模块脱离复位并使能 */
    GPIO_InitStructure.GPIO_Pin  = WIFI_EN_PIN | WIFI_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(WIFI_EN_PORT, WIFI_EN_PIN);
    GPIO_SetBits(WIFI_RST_PORT, WIFI_RST_PIN);

    USART_InitStructure.USART_BaudRate            = ESP8266_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity               = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &USART_InitStructure);

    /* 优先级 6 低于 configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5)，
       且本中断不调用任何 FreeRTOS API，安全 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART3, ENABLE);
    ESP8266_RxFlush();
}

void ESP8266_RxFlush(void)
{
    s_rxTail = s_rxHead;
}

uint16_t ESP8266_RxAvailable(void)
{
    return (uint16_t)((s_rxHead - s_rxTail) & RX_MASK);
}

uint8_t ESP8266_RxPop(void)
{
    uint8_t d = s_rxBuf[s_rxTail];
    s_rxTail = (uint16_t)((s_rxTail + 1u) & RX_MASK);
    return d;
}

void ESP8266_SendRaw(const uint8_t *buf, uint16_t len)
{
    while (len--)
    {
        while (USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET)
        {
        }
        USART_SendData(USART3, (uint16_t)(*buf++));
    }
}

void ESP8266_SendStr(const char *str)
{
    if (str)
    {
        ESP8266_SendRaw((const uint8_t *)str, (uint16_t)strlen(str));
    }
}

/* 等待 AT 响应：把收到的字节累积成滑动窗口，命中 expect 返回 1，
   命中 alt（如 ERROR）或超时返回 0。等待期间用 vTaskDelay 让出 CPU。 */
static uint8_t ESP_WaitFor(const char *expect, const char *alt, uint32_t timeoutMs)
{
    char acc[160];
    uint16_t n = 0;
    uint32_t waited = 0;

    acc[0] = 0;
    while (waited < timeoutMs)
    {
        while (ESP8266_RxAvailable())
        {
            char c = (char)ESP8266_RxPop();

            if (n < (uint16_t)(sizeof(acc) - 1))
            {
                acc[n++] = c;
                acc[n] = 0;
            }
            else
            {
                memmove(acc, acc + 1, sizeof(acc) - 2);
                acc[sizeof(acc) - 2] = c;
                acc[sizeof(acc) - 1] = 0;
            }

            if (strstr(acc, expect) != 0)
            {
                return 1;
            }
            if (alt && strstr(acc, alt) != 0)
            {
                return 0;
            }
        }
        vTaskDelay(1);
        waited++;
    }
    return 0;
}

uint8_t ESP8266_AT(const char *cmd, const char *expect,
                   const char *alt, uint32_t timeoutMs)
{
    ESP8266_RxFlush();
    ESP8266_SendStr(cmd);
    ESP8266_SendStr("\r\n");
    return ESP_WaitFor(expect, alt, timeoutMs);
}

uint8_t ESP8266_ConnectWiFi(void)
{
    char cmd[128];

    /* 硬件复位模块，避免残留连接状态 */
    GPIO_ResetBits(WIFI_RST_PORT, WIFI_RST_PIN);
    vTaskDelay(200);
    GPIO_SetBits(WIFI_RST_PORT, WIFI_RST_PIN);
    vTaskDelay(1000);
    ESP8266_RxFlush();

    if (!ESP8266_AT("AT", "OK", "ERROR", 1000)) return 0;
    if (!ESP8266_AT("ATE0", "OK", "ERROR", 1000)) return 0;          /* 关回显 */
    if (!ESP8266_AT("AT+CWMODE=1", "OK", "ERROR", 2000)) return 0;    /* Station 模式 */
    if (!ESP8266_AT("AT+RST", "ready", "ERROR", 5000)) return 0;
    vTaskDelay(1000);

    /* 拼接 CWJAP，注意 ESP8266 AT 固件要求引号内为明文 */
    strcpy(cmd, "AT+CWJAP=\"");
    strcat(cmd, WIFI_SSID);
    strcat(cmd, "\",\"");
    strcat(cmd, WIFI_PASSWORD);
    strcat(cmd, "\"");
    if (!ESP8266_AT(cmd, "WIFI GOT IP", "FAIL", 15000)) return 0;

    if (!ESP8266_AT("AT+CIPMUX=0", "OK", "ERROR", 2000)) return 0;     /* 单连接 */
    if (!ESP8266_AT("AT+CIPMODE=1", "OK", "ERROR", 2000)) return 0;    /* 透传 */
    return 1;
}

uint8_t ESP8266_ConnectTCP(const char *host, uint16_t port)
{
    char cmd[128];
    char portStr[8];
    uint16_t i = 0;
    uint16_t v = port;

    /* 简易十进制转换，避免引入 stdio */
    char tmp[6];
    uint16_t t = 0;
    if (v == 0)
    {
        tmp[t++] = '0';
    }
    while (v)
    {
        tmp[t++] = (char)('0' + v % 10);
        v /= 10;
    }
    while (t)
    {
        portStr[i++] = tmp[--t];
    }
    portStr[i] = 0;

    strcpy(cmd, "AT+CIPSTART=\"TCP\",\"");
    strcat(cmd, host);
    strcat(cmd, "\",");
    strcat(cmd, portStr);
    if (!ESP8266_AT(cmd, "CONNECT", "ERROR", 10000)) return 0;
    if (!ESP8266_AT("AT+CIPSEND", ">", "ERROR", 3000)) return 0;

    ESP8266_RxFlush();
    s_linkUp = 1;
    return 1;
}

void ESP8266_CloseLink(void)
{
    if (!s_linkUp) return;
    s_linkUp = 0;

    /* "+++" 不带回车，退出透传模式 */
    ESP8266_SendStr("+++");
    vTaskDelay(1000);
    ESP8266_AT("AT+CIPCLOSE", "OK", "ERROR", 2000);
    ESP8266_RxFlush();
}
