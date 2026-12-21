/**
  ******************************************************************************
  * @file    key.c
  * @brief   按键驱动：KEY1=PA0, KEY2=PC13，按下低电平
  *          软件消抖 + 松手检测，返回单次按键事件
  ******************************************************************************
  */
#include "key.h"
#include "systick.h"

void KEY_Init(void)
{
    /* PA0: 浮空输入（板上已有上拉电阻） */
    RCC->APB2ENR |= KEY1_RCC;
    KEY1_PORT->CRL &= ~(0xFUL << (KEY1_PIN * 4));   /* PA0 在 CRL */
    KEY1_PORT->CRL |=  (0x4UL << (KEY1_PIN * 4));   /* CNF=01 浮空输入 */

    /* PC13: 浮空输入（在 CRH） */
    RCC->APB2ENR |= KEY2_RCC;
    KEY2_PORT->CRH &= ~(0xFUL << ((KEY2_PIN - 8) * 4));
    KEY2_PORT->CRH |=  (0x4UL << ((KEY2_PIN - 8) * 4));
}

/**
  * @brief  扫描按键，检测到按下并消抖后返回键值；必须松开后才再次响应
  */
uint8_t KEY_Scan(void)
{
    static uint8_t key_released = 1;

    if (KEY1_READ() == 0 || KEY2_READ() == 0) {
        Delay_ms(20);                       /* 消抖 */
        if (KEY1_READ() == 0 && key_released) {
            key_released = 0;
            while (KEY1_READ() == 0);       /* 等待松手 */
            return KEY_1;
        }
        if (KEY2_READ() == 0 && key_released) {
            key_released = 0;
            while (KEY2_READ() == 0);
            return KEY_2;
        }
    } else {
        key_released = 1;
    }
    return KEY_NONE;
}
