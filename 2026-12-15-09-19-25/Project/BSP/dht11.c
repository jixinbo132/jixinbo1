/**
  ******************************************************************************
  * @file    dht11.c
  * @brief   DHT11 单总线驱动（严格遵循奥松电子 DHT11 手册时序）
  *          数据脚 PE6，需外接 4.7kΩ 上拉（指南者接口板已带）
  *          时序: 起始低20ms -> 释放 -> 响应低83us/高87us
  *                -> 40bit(每bit低54us, 高24us=0 / 高71us=1)
  ******************************************************************************
  */
#include "dht11.h"
#include "systick.h"

#define DHT11_SET_LOW()   (DHT11_PORT->BRR  = (1UL << DHT11_PIN))
#define DHT11_SET_HIGH()  (DHT11_PORT->BSRR = (1UL << DHT11_PIN))
#define DHT11_READ()      ((DHT11_PORT->IDR >> DHT11_PIN) & 0x01)

/* PE6 在 CRL 中的配置位 [27:24] */
#define DHT11_CRL_MASK    (0xFUL << (DHT11_PIN * 4))

/** PE6 切换为推挽输出（50MHz） */
static void DHT11_IO_Out(void)
{
    DHT11_PORT->CRL &= ~DHT11_CRL_MASK;
    DHT11_PORT->CRL |=  (0x3UL << (DHT11_PIN * 4));   /* CNF=00,MODE=11 */
}

/** PE6 切换为上拉输入（利用板上/内部上拉，总线空闲为高） */
static void DHT11_IO_In(void)
{
    DHT11_PORT->CRL &= ~DHT11_CRL_MASK;
    DHT11_PORT->CRL |=  (0x8UL << (DHT11_PIN * 4));   /* CNF=10,MODE=00 上拉 */
    DHT11_PORT->BSRR = (1UL << DHT11_PIN);            /* 上拉电阻使能 */
}

/** 等待总线电平变为 level，带超时（单位 us），返回 0=成功 1=超时 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint32_t timeout_us)
{
    uint32_t t = 0;
    while (DHT11_READ() != level) {
        Delay_us(1);
        if (++t > timeout_us) return 1;
    }
    return 0;
}

void DHT11_Init(void)
{
    RCC->APB2ENR |= DHT11_RCC;   /* 使能 GPIOE 时钟 */
    DHT11_IO_In();               /* 空闲保持高电平 */
}

/**
  * @brief  读取一次 DHT11
  * @retval 0=成功, 1=失败（无响应/超时/校验错误）
  */
uint8_t DHT11_Read(DHT11_Data *data)
{
    uint8_t buf[5] = {0};
    uint8_t i, j;

    /* ---- 1. 主机发送起始信号：拉低 20ms ---- */
    DHT11_IO_Out();
    DHT11_SET_LOW();
    Delay_ms(20);
    DHT11_SET_HIGH();
    Delay_us(30);                /* 释放总线 Tgo: 10~35us */
    DHT11_IO_In();

    /* ---- 2. 等待 DHT11 响应：低 83us + 高 87us ---- */
    if (DHT11_WaitLevel(0, 100)) return 1;   /* 等待响应低电平 */
    if (DHT11_WaitLevel(1, 100)) return 1;   /* 低变高，等待响应高结束 */

    /* ---- 3. 读取 40bit 数据（高位先传） ---- */
    for (i = 0; i < 5; i++) {
        uint8_t byte = 0;
        for (j = 0; j < 8; j++) {
            if (DHT11_WaitLevel(0, 100)) return 1;   /* 每bit起始低电平 54us */
            Delay_us(40);                             /* 在 40us 处采样判断高低 */
            byte <<= 1;
            if (DHT11_READ()) byte |= 1;              /* >40us 仍高 => 数据1 */
        }
        buf[i] = byte;
    }

    /* ---- 4. 校验和 ---- */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4]) return 1;

    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    data->temp_int = buf[2];
    data->temp_dec = buf[3];
    data->temp_neg = (buf[3] & 0x80) ? 1 : 0;   /* Bit7=1 表示负温度 */
    if (data->temp_neg) data->temp_dec &= 0x7F;

    return 0;
}
