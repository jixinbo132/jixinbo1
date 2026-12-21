#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

/**
 * @file    bsp_mpu6050.h
 * @brief   MPU-6050 六轴传感器（GPIO 模拟 I2C，只用三轴加速度做计步）
 *
 * 接线（野火指南者）：
 *   VCC -> 3V3, GND -> GND
 *   SCL -> PB6, SDA -> PB7（与板载 AT24C02 同一 I2C1 总线，地址不同不冲突）
 *   AD0 悬空（模块自带下拉，7 位地址 0x68，写地址 0xD0）
 *   INT / XDA / XCL 不接
 */
#include "stm32f10x.h"

/* 软件 I2C 引脚：开漏输出 + 总线外部上拉 */
#define MPU_I2C_PORT        GPIOB
#define MPU_I2C_CLK         RCC_APB2Periph_GPIOB
#define MPU_SCL_PIN         GPIO_Pin_6
#define MPU_SDA_PIN         GPIO_Pin_7

#define MPU6050_ADDR_WR     0xD0    /* AD0=0 → 0x68 << 1 */
#define MPU6050_ADDR_RD     0xD1

/* 常用寄存器 */
#define MPU_REG_SMPLRT_DIV  0x19
#define MPU_REG_CONFIG      0x1A
#define MPU_REG_GYRO_CFG    0x1B
#define MPU_REG_ACCEL_CFG   0x1C
#define MPU_REG_ACCEL_XH    0x3B
#define MPU_REG_PWR_MGMT1   0x6B
#define MPU_REG_WHO_AM_I    0x75

/* ±2g 量程：1g = 16384 LSB */
#define MPU_ACCEL_1G_LSB    16384

uint8_t MPU6050_Init(void);     /* 返回 1=检测到芯片并完成配置 */
uint8_t MPU6050_Check(void);    /* WHO_AM_I 是否为 0x68 */
uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);

#endif /* __BSP_MPU6050_H */
