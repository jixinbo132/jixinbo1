#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/* DHT11 data pin PE6, VCC 3.3V, 4.7k pull-up on DATA line */
#define DHT11_GPIO_PORT    GPIOE
#define DHT11_GPIO_CLK     RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PIN     GPIO_Pin_6

#define DHT11_DQ_LOW()     GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DQ_HIGH()    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DQ_READ()    GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

#define DHT11_OK           0
#define DHT11_ERR_NORESP   1
#define DHT11_ERR_TIMEOUT  2
#define DHT11_ERR_CHECKSUM 3

typedef struct {
    uint8_t humi_int;
    uint8_t humi_dec;
    uint8_t temp_int;
    uint8_t temp_dec;
    uint8_t temp_neg;   /* 1 = negative temperature */
} DHT11_Data;

void DHT11_Init(void);
void DHT11_DelayMs(uint32_t ms);
uint8_t DHT11_ReadData(DHT11_Data *data);

#endif /* __BSP_DHT11_H */
