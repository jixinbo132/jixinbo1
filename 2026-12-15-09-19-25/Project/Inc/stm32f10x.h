#ifndef __STM32F10X_H
#define __STM32F10X_H

#ifdef __cplusplus
extern "C" {
#endif

/* ===================== 基础类型 ===================== */
typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;
typedef signed char        int8_t;
typedef signed short       int16_t;
typedef signed int         int32_t;
typedef unsigned long long uint64_t;

typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t  u8;

#define __IO volatile
#define __I  volatile const
#define __O  volatile
#define NULL ((void *)0)

/* 系统时钟频率（SystemInit 配置为 72MHz） */
#define SystemCoreClock 72000000UL

/* ===================== 基地址 ===================== */
#define FLASH_BASE      ((uint32_t)0x08000000)
#define SRAM_BASE       ((uint32_t)0x20000000)
#define PERIPH_BASE     ((uint32_t)0x40000000)
#define APB1PERIPH_BASE PERIPH_BASE
#define APB2PERIPH_BASE (PERIPH_BASE + 0x10000)
#define AHBPERIPH_BASE  (PERIPH_BASE + 0x20000)

/* ===================== RCC ===================== */
#define RCC_BASE (AHBPERIPH_BASE + 0x1000)   /* 0x40021000 */
typedef struct {
    __IO uint32_t CR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t APB2RSTR;
    __IO uint32_t APB1RSTR;
    __IO uint32_t AHBENR;
    __IO uint32_t APB2ENR;
    __IO uint32_t APB1ENR;
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;
#define RCC ((RCC_TypeDef *)RCC_BASE)

#define RCC_CR_HSION      (1UL << 0)
#define RCC_CR_HSIRDY     (1UL << 1)
#define RCC_CR_HSEON      (1UL << 16)
#define RCC_CR_HSERDY     (1UL << 17)
#define RCC_CR_PLLON      (1UL << 24)
#define RCC_CR_PLLRDY     (1UL << 25)

#define RCC_CFGR_SW_PLL   (2UL << 0)
#define RCC_CFGR_SWS_PLL  (2UL << 2)
#define RCC_CFGR_HPRE_DIV1   (0UL << 4)
#define RCC_CFGR_PPRE1_DIV2  (4UL << 8)
#define RCC_CFGR_PPRE2_DIV1  (0UL << 11)
#define RCC_CFGR_PLLSRC      (1UL << 16)   /* HSE 作为 PLL 输入 */
#define RCC_CFGR_PLLMUL9     (7UL << 18)   /* x9 -> 72MHz */

#define RCC_APB2ENR_AFIOEN   (1UL << 0)
#define RCC_APB2ENR_IOPAEN   (1UL << 2)
#define RCC_APB2ENR_IOPBEN   (1UL << 3)
#define RCC_APB2ENR_IOPCEN   (1UL << 4)
#define RCC_APB2ENR_IOPDEN   (1UL << 5)
#define RCC_APB2ENR_IOPEEN   (1UL << 6)
#define RCC_APB2ENR_IOPFEN   (1UL << 7)
#define RCC_APB2ENR_IOPGEN   (1UL << 8)
#define RCC_APB2ENR_ADC1EN   (1UL << 9)
#define RCC_APB2ENR_TIM1EN   (1UL << 11)
#define RCC_APB2ENR_USART1EN (1UL << 14)
#define RCC_APB1ENR_TIM2EN   (1UL << 0)
#define RCC_APB1ENR_TIM3EN   (1UL << 1)
#define RCC_APB1ENR_TIM4EN   (1UL << 2)
#define RCC_AHBENR_FSMCEN    (1UL << 8)   /* FSMCEN, AHBENR bit8（bit6 是 CRCEN） */

/* ===================== GPIO ===================== */
#define GPIOA_BASE (APB2PERIPH_BASE + 0x0800)
#define GPIOB_BASE (APB2PERIPH_BASE + 0x0C00)
#define GPIOC_BASE (APB2PERIPH_BASE + 0x1000)
#define GPIOD_BASE (APB2PERIPH_BASE + 0x1400)
#define GPIOE_BASE (APB2PERIPH_BASE + 0x1800)
#define GPIOF_BASE (APB2PERIPH_BASE + 0x1C00)
#define GPIOG_BASE (APB2PERIPH_BASE + 0x2000)

typedef struct {
    __IO uint32_t CRL;
    __IO uint32_t CRH;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t BRR;
    __IO uint32_t LCKR;
} GPIO_TypeDef;
#define GPIOA ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD ((GPIO_TypeDef *)GPIOD_BASE)
#define GPIOE ((GPIO_TypeDef *)GPIOE_BASE)
#define GPIOF ((GPIO_TypeDef *)GPIOF_BASE)
#define GPIOG ((GPIO_TypeDef *)GPIOG_BASE)

/* ===================== AFIO / EXTI ===================== */
#define AFIO_BASE (APB2PERIPH_BASE + 0x0000)   /* 0x40010000 */
typedef struct {
    __IO uint32_t EVCR;
    __IO uint32_t MAPR;
    __IO uint32_t EXTICR[4];
    uint32_t RESERVED0;
    __IO uint32_t MAPR2;
} AFIO_TypeDef;
#define AFIO ((AFIO_TypeDef *)AFIO_BASE)

#define EXTI_BASE (APB2PERIPH_BASE + 0x0400)   /* 0x40010400 */
typedef struct {
    __IO uint32_t IMR;
    __IO uint32_t EMR;
    __IO uint32_t RTSR;
    __IO uint32_t FTSR;
    __IO uint32_t SWIER;
    __IO uint32_t PR;
} EXTI_TypeDef;
#define EXTI ((EXTI_TypeDef *)EXTI_BASE)

/* ===================== TIM ===================== */
#define TIM2_BASE  (APB1PERIPH_BASE + 0x0000)
#define TIM3_BASE  (APB1PERIPH_BASE + 0x0400)
#define TIM4_BASE  (APB1PERIPH_BASE + 0x0800)
typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SMCR;
    __IO uint32_t DIER;
    __IO uint32_t SR;
    __IO uint32_t EGR;
    __IO uint32_t CCMR1;
    __IO uint32_t CCMR2;
    __IO uint32_t CCER;
    __IO uint32_t CNT;
    __IO uint32_t PSC;
    __IO uint32_t ARR;
    __IO uint32_t RCR;
    __IO uint32_t CCR1;
    __IO uint32_t CCR2;
    __IO uint32_t CCR3;
    __IO uint32_t CCR4;
    __IO uint32_t BDTR;
    __IO uint32_t DCR;
    __IO uint32_t DMAR;
} TIM_TypeDef;
#define TIM2 ((TIM_TypeDef *)TIM2_BASE)
#define TIM3 ((TIM_TypeDef *)TIM3_BASE)
#define TIM4 ((TIM_TypeDef *)TIM4_BASE)

/* ===================== FSMC ===================== */
#define FSMC_BANK1_BASE  ((uint32_t)0xA0000000)
#define FSMC_BANK1E_BASE ((uint32_t)0xA0000104)
typedef struct {
    __IO uint32_t BTCR[8];   /* BCR1,BTR1,BCR2,BTR2,BCR3,BTR3,BCR4,BTR4 */
} FSMC_Bank1_TypeDef;
typedef struct {
    __IO uint32_t BWTR[7];
} FSMC_Bank1E_TypeDef;
#define FSMC_Bank1  ((FSMC_Bank1_TypeDef *)FSMC_BANK1_BASE)
#define FSMC_Bank1E ((FSMC_Bank1E_TypeDef *)FSMC_BANK1E_BASE)

/* FSMC Bank1 区1 (NE1) 映射地址 */
#define FSMC_LCD_CMD   ((volatile uint16_t *)0x60000000)  /* RS(A16)=0 -> 命令 */
#define FSMC_LCD_DATA  ((volatile uint16_t *)0x60020000)  /* RS(A16)=1 -> 数据 */

/* ===================== FLASH ===================== */
#define FLASH_R_BASE (APB2PERIPH_BASE + 0x2000)  /* 0x40022000 */
typedef struct {
    __IO uint32_t ACR;
    __IO uint32_t KEYR;
    __IO uint32_t OPTKEYR;
    __IO uint32_t SR;
    __IO uint32_t CR;
    __IO uint32_t AR;
    __IO uint32_t RESERVED;
    __IO uint32_t OBR;
    __IO uint32_t WRPR;
} FLASH_TypeDef;
#define FLASH ((FLASH_TypeDef *)FLASH_R_BASE)
#define FLASH_ACR_LATENCY_2 (2UL << 0)
#define FLASH_ACR_PRFTBE    (1UL << 4)

/* ===================== Cortex-M3 内核 ===================== */
#define SCS_BASE      ((uint32_t)0xE000E000)
#define SysTick_BASE  (SCS_BASE + 0x0010)
#define NVIC_BASE     (SCS_BASE + 0x0100)
#define SCB_BASE      (SCS_BASE + 0x0D00)

typedef struct {
    __IO uint32_t CTRL;
    __IO uint32_t LOAD;
    __IO uint32_t VAL;
    __IO uint32_t CALIB;
} SysTick_TypeDef;
#define SysTick ((SysTick_TypeDef *)SysTick_BASE)
#define SysTick_CTRL_ENABLE     (1UL << 0)
#define SysTick_CTRL_TICKINT    (1UL << 1)
#define SysTick_CTRL_CLKSOURCE  (1UL << 2)
#define SysTick_CTRL_COUNTFLAG  (1UL << 16)

typedef struct {
    __IO uint32_t ISER[8];
    uint32_t RESERVED0[24];
    __IO uint32_t ICER[8];
    uint32_t RESERVED1[24];
    __IO uint32_t ISPR[8];
    uint32_t RESERVED2[24];
    __IO uint32_t ICPR[8];
    uint32_t RESERVED3[24];
    __IO uint32_t IABR[8];
    uint32_t RESERVED4[56];
    __IO uint8_t  IPR[240];
} NVIC_TypeDef;
#define NVIC ((NVIC_TypeDef *)NVIC_BASE)

typedef struct {
    __IO uint32_t CPUID;
    __IO uint32_t ICSR;
    __IO uint32_t VTOR;
    __IO uint32_t AIRCR;
    __IO uint32_t SCR;
    __IO uint32_t CCR;
    __IO uint8_t  SHPR[12];
    __IO uint32_t SHCSR;
} SCB_TypeDef;
#define SCB ((SCB_TypeDef *)SCB_BASE)
#define SCB_AIRCR_VECTKEY   (0x5FAUL << 16)
#define SCB_AIRCR_SYSRESETREQ (1UL << 2)

/* ===================== 中断向量号 ===================== */
#define SysTick_IRQn    (-1)
#define EXTI0_IRQn      6
#define EXTI1_IRQn      7
#define EXTI2_IRQn      8
#define EXTI3_IRQn      9
#define EXTI4_IRQn      10
#define EXTI9_5_IRQn    23
#define EXTI15_10_IRQn  40

/* ===================== 内核指令 ===================== */
#define __NOP()   __asm volatile ("nop")
#define __WFI()   __asm volatile ("wfi")
#define __disable_irq() __asm volatile ("cpsid i")
#define __enable_irq()  __asm volatile ("cpsie i")

static inline void NVIC_EnableIRQ(int IRQn)
{
    NVIC->ISER[(uint32_t)((int32_t)IRQn) >> 5] = (uint32_t)(1UL << (((uint32_t)((int32_t)IRQn)) & 0x1F));
}
static inline void NVIC_DisableIRQ(int IRQn)
{
    NVIC->ICER[(uint32_t)((int32_t)IRQn) >> 5] = (uint32_t)(1UL << (((uint32_t)((int32_t)IRQn)) & 0x1F));
}
static inline void NVIC_SetPriority(int IRQn, uint32_t priority)
{
    NVIC->IPR[(uint32_t)((int32_t)IRQn)] = (uint8_t)(priority & 0xFF);
}

/* ===================== 常用宏 ===================== */
#define BIT(x)  (1UL << (x))

/* 系统初始化函数（system_stm32f10x.c 中实现） */
void SystemInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __STM32F10X_H */
