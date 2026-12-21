/**
 * @file    bsp_dht11.c
 * @brief   DHT11 单总线温湿度采集（数据脚 PE6）
 *          时序：主机拉低 >=18ms -> 释放并等待响应 -> 40bit 数据（校验和）
 */
#include "bsp_dht11.h"

/* 72MHz 下的近似微秒延时（volatile 保证循环不被优化掉） */
static void DHT11_Delay_us(uint32_t us)
{
    volatile uint32_t i;
    while (us--) {
        for (i = 0; i < 18; i++) {
            __asm volatile ("nop");
        }
    }
}

static void DHT11_IO_Out(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DHT11_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

static void DHT11_IO_In(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DHT11_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
    DHT11_IO_Out();
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);
}

/* 等待电平出现，带超时保护，避免传感器断开时死循环 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint32_t us_timeout)
{
    while (DHT11_DQ_IN != level) {
        if (us_timeout-- == 0) return 0;
        DHT11_Delay_us(1);
    }
    return 1;
}

static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, byte = 0;

    for (i = 0; i < 8; i++) {
        /* 每 bit 以 50us 低电平开始 */
        if (!DHT11_WaitLevel(0, 100)) return 0;
        /* 高电平 26~28us 为 0，70us 为 1 */
        DHT11_Delay_us(40);
        byte <<= 1;
        if (DHT11_DQ_IN) byte |= 1;
        /* 等待该 bit 剩余高电平结束 */
        if (!DHT11_WaitLevel(0, 100)) return 0;
    }
    return byte;
}

uint8_t DHT11_Read(DHT11_Data_t *data)
{
    uint8_t buf[5], i, sum;

    if (!data) return 0;

    /* ---- 起始信号 ---- */
    DHT11_IO_Out();
    GPIO_ResetBits(DHT11_PORT, DHT11_PIN);
    DHT11_Delay_us(20000);        /* >= 18ms */
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);
    DHT11_Delay_us(30);           /* 20~40us */

    /* ---- 响应信号：DHT 拉低 80us 再拉高 80us ---- */
    DHT11_IO_In();
    if (!DHT11_WaitLevel(0, 100)) return 0;
    if (!DHT11_WaitLevel(1, 100)) return 0;

    /* ---- 读取 5 字节 ---- */
    for (i = 0; i < 5; i++) {
        buf[i] = DHT11_ReadByte();
    }

    /* 释放总线 */
    DHT11_IO_Out();
    GPIO_SetBits(DHT11_PORT, DHT11_PIN);

    sum = (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]);
    if (sum != buf[4]) return 0;

    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    data->temp_int = buf[2];
    data->temp_dec = buf[3];
    return 1;
}
