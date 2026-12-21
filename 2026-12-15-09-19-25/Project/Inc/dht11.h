#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/* DHT11 数据脚：指南者板载 DHT11/DS18B20 接口 -> PE6 */
#define DHT11_PORT   GPIOE
#define DHT11_PIN    6
#define DHT11_RCC    RCC_APB2ENR_IOPEEN

typedef struct {
    uint8_t humi_int;     /* 湿度整数 */
    uint8_t humi_dec;     /* 湿度小数 */
    uint8_t temp_int;     /* 温度整数 */
    uint8_t temp_dec;     /* 温度小数 */
    uint8_t temp_neg;     /* 1=负温度 */
} DHT11_Data;

void    DHT11_Init(void);
uint8_t DHT11_Read(DHT11_Data *data);   /* 返回 0=成功, 1=失败 */

#endif
