/**
 * @file    bsp_mpu6050.c
 * @brief   MPU-6050 驱动：GPIO 模拟 I2C（PB6=SCL / PB7=SDA）
 *
 * 与原工程兼容：
 *  - 不用硬件 I2C 外设、不用中断、不用 SysTick，只用 GPIO + 软件空循环延时
 *  - 软件 I2C 允许被 FreeRTOS 抢占（I2C 无时钟超时要求），故不进临界区，
 *    避免长时间关中断影响串口/DHT11 时序
 *  - 只有计步任务访问本总线，天然互斥
 */
#include "bsp_mpu6050.h"

#define SCL_H()   GPIO_SetBits(MPU_I2C_PORT, MPU_SCL_PIN)
#define SCL_L()   GPIO_ResetBits(MPU_I2C_PORT, MPU_SCL_PIN)
#define SDA_H()   GPIO_SetBits(MPU_I2C_PORT, MPU_SDA_PIN)
#define SDA_L()   GPIO_ResetBits(MPU_I2C_PORT, MPU_SDA_PIN)
#define SDA_R()   GPIO_ReadInputDataBit(MPU_I2C_PORT, MPU_SDA_PIN)

/* 半周期约 3us → I2C 约 150kHz（MPU6050 支持 400kHz） */
static void I2C_Delay(void)
{
    volatile uint16_t i;
    for (i = 0; i < 40; i++) { __asm volatile ("nop"); }
}

static void MPU_DelayMs(uint32_t ms)
{
    volatile uint32_t i;
    while (ms--) {
        for (i = 0; i < 12000; i++) { __asm volatile ("nop"); }
    }
}

static void I2C_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(MPU_I2C_CLK, ENABLE);
    gpio.GPIO_Pin   = MPU_SCL_PIN | MPU_SDA_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;   /* 开漏：写 1 即释放总线，靠上拉变高 */
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU_I2C_PORT, &gpio);
    SCL_H();
    SDA_H();
}

/* ---------------- 软件 I2C 基本时序 ---------------- */
static void I2C_Start(void)
{
    SDA_H(); SCL_H();
    I2C_Delay();
    SDA_L();              /* SCL 高时 SDA 下降沿 = START */
    I2C_Delay();
    SCL_L();
    I2C_Delay();
}

static void I2C_Stop(void)
{
    SCL_L(); SDA_L();
    I2C_Delay();
    SCL_H();
    I2C_Delay();
    SDA_H();              /* SCL 高时 SDA 上升沿 = STOP */
    I2C_Delay();
}

static uint8_t I2C_WaitAck(void)
{
    uint8_t ack;
    SDA_H();              /* 释放数据线，等从机拉低 */
    I2C_Delay();
    SCL_H();
    I2C_Delay();
    ack = SDA_R() ? 0 : 1;
    SCL_L();
    I2C_Delay();
    return ack;
}

static void I2C_SendAck(uint8_t ack)
{
    SCL_L();
    if (ack) SDA_L(); else SDA_H();   /* ack=1 → 拉低 SDA 继续读 */
    I2C_Delay();
    SCL_H();
    I2C_Delay();
    SCL_L();
    I2C_Delay();
    SDA_H();
}

static void I2C_WriteByte(uint8_t b)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        SCL_L();
        if (b & 0x80) SDA_H(); else SDA_L();
        b = (uint8_t)(b << 1);
        I2C_Delay();
        SCL_H();          /* 上升沿锁存 */
        I2C_Delay();
    }
    SCL_L();
    I2C_Delay();
}

static uint8_t I2C_ReadByte(void)
{
    uint8_t i, v = 0;
    SDA_H();
    for (i = 0; i < 8; i++) {
        SCL_L();
        I2C_Delay();
        SCL_H();
        I2C_Delay();
        v = (uint8_t)((v << 1) | (uint8_t)(SDA_R() ? 1 : 0));
    }
    SCL_L();
    I2C_Delay();
    return v;
}

/* ---------------- 寄存器读写 ---------------- */
static uint8_t MPU_WriteReg(uint8_t reg, uint8_t val)
{
    I2C_Start();
    I2C_WriteByte(MPU6050_ADDR_WR);
    if (!I2C_WaitAck()) { I2C_Stop(); return 0; }
    I2C_WriteByte(reg);
    if (!I2C_WaitAck()) { I2C_Stop(); return 0; }
    I2C_WriteByte(val);
    if (!I2C_WaitAck()) { I2C_Stop(); return 0; }
    I2C_Stop();
    return 1;
}

static uint8_t MPU_ReadRegs(uint8_t reg, uint8_t *buf, uint8_t n)
{
    uint8_t i;
    I2C_Start();
    I2C_WriteByte(MPU6050_ADDR_WR);
    if (!I2C_WaitAck()) { I2C_Stop(); return 0; }
    I2C_WriteByte(reg);
    if (!I2C_WaitAck()) { I2C_Stop(); return 0; }

    I2C_Start();          /* 重复起始 */
    I2C_WriteByte(MPU6050_ADDR_RD);
    if (!I2C_WaitAck()) { I2C_Stop(); return 0; }
    for (i = 0; i < n; i++) {
        buf[i] = I2C_ReadByte();
        I2C_SendAck(i + 1 < n);   /* 最后一字节回 NACK */
    }
    I2C_Stop();
    return 1;
}

uint8_t MPU6050_Check(void)
{
    uint8_t v = 0;
    if (!MPU_ReadRegs(MPU_REG_WHO_AM_I, &v, 1)) return 0;
    return (v == 0x68) ? 1 : 0;
}

uint8_t MPU6050_Init(void)
{
    I2C_GPIO_Init();

    /* 上电后给传感器一点稳定时间，再唤醒（PWR_MGMT_1 清 SLEEP） */
    MPU_DelayMs(100);
    if (!MPU_WriteReg(MPU_REG_PWR_MGMT1, 0x00)) return 0;
    MPU_DelayMs(50);
    if (!MPU6050_Check()) return 0;

    /* 采样率 1kHz/(1+7)=125Hz；DLPF 约 44Hz；陀螺 ±250dps；加速度 ±2g */
    if (!MPU_WriteReg(MPU_REG_SMPLRT_DIV, 0x07)) return 0;
    if (!MPU_WriteReg(MPU_REG_CONFIG,     0x03)) return 0;
    if (!MPU_WriteReg(MPU_REG_GYRO_CFG,   0x00)) return 0;
    if (!MPU_WriteReg(MPU_REG_ACCEL_CFG,  0x00)) return 0;
    return 1;
}

uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t b[6];
    if (!MPU_ReadRegs(MPU_REG_ACCEL_XH, b, 6)) return 0;
    if (ax) *ax = (int16_t)((uint16_t)b[0] << 8 | b[1]);
    if (ay) *ay = (int16_t)((uint16_t)b[2] << 8 | b[3]);
    if (az) *az = (int16_t)((uint16_t)b[4] << 8 | b[5]);
    return 1;
}
