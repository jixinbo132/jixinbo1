#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/* DHT11 数据脚：PE6（原理图 J16/J17 扩展口） */
#define DHT11_PORT   GPIOE
#define DHT11_PIN    GPIO_Pin_6
#define DHT11_DQ_IN  GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN)

typedef struct {
    uint8_t humi_int;
    uint8_t humi_dec;
    uint8_t temp_int;
    uint8_t temp_dec;
} DHT11_Data_t;

void    DHT11_Init(void);
uint8_t DHT11_Read(DHT11_Data_t *data);   /* 1 = 成功且校验通过 */

#endif /* __BSP_DHT11_H */
