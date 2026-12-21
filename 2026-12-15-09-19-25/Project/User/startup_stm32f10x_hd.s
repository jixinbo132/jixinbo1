;******************************************************************************
;  startup_stm32f10x_hd.s
;  STM32F103xE 大容量产品启动文件（精简版）
;  栈/堆配置 + 中断向量表 + 复位处理，SystemInit 后跳转到 main
;******************************************************************************

Stack_Size      EQU     0x00000400
                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
__initial_sp

Heap_Size       EQU     0x00000200
                AREA    HEAP, NOINIT, READWRITE, ALIGN=3
__heap_base
Heap_Mem        SPACE   Heap_Size
__heap_limit

                PRESERVE8
                THUMB

;------------------------ 中断向量表 ------------------------
                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors
                EXPORT  __Vectors_End
                EXPORT  __Vectors_Size

__Vectors       DCD     __initial_sp               ; 0  栈顶
                DCD     Reset_Handler              ; 1  复位
                DCD     NMI_Handler                ; 2  NMI
                DCD     HardFault_Handler          ; 3  硬fault
                DCD     MemManage_Handler          ; 4
                DCD     BusFault_Handler           ; 5
                DCD     UsageFault_Handler         ; 6
                DCD     0                          ; 7  保留
                DCD     0                          ; 8
                DCD     0                          ; 9
                DCD     0                          ; 10
                DCD     SVC_Handler                ; 11
                DCD     DebugMon_Handler           ; 12
                DCD     0                          ; 13 保留
                DCD     PendSV_Handler             ; 14
                DCD     SysTick_Handler            ; 15 SysTick

; 外部中断 0~59（本工程用到 SysTick，其余指向默认）
                DCD     Default_Handler            ; 0  WWDG
                DCD     Default_Handler            ; 1  PVD
                DCD     Default_Handler            ; 2  TAMPER
                DCD     Default_Handler            ; 3  RTC
                DCD     Default_Handler            ; 4  FLASH
                DCD     Default_Handler            ; 5  RCC
                DCD     Default_Handler            ; 6  EXTI0
                DCD     Default_Handler            ; 7  EXTI1
                DCD     Default_Handler            ; 8  EXTI2
                DCD     Default_Handler            ; 9  EXTI3
                DCD     Default_Handler            ; 10 EXTI4
                DCD     Default_Handler            ; 11 DMA1_CH1
                DCD     Default_Handler            ; 12 DMA1_CH2
                DCD     Default_Handler            ; 13 DMA1_CH3
                DCD     Default_Handler            ; 14 DMA1_CH4
                DCD     Default_Handler            ; 15 DMA1_CH5
                DCD     Default_Handler            ; 16 DMA1_CH6
                DCD     Default_Handler            ; 17 DMA1_CH7
                DCD     Default_Handler            ; 18 ADC1_2
                DCD     Default_Handler            ; 19 USB_HP_CAN_TX
                DCD     Default_Handler            ; 20 USB_LP_CAN_RX0
                DCD     Default_Handler            ; 21 CAN_RX1
                DCD     Default_Handler            ; 22 CAN_SCE
                DCD     Default_Handler            ; 23 EXTI9_5
                DCD     Default_Handler            ; 24 TIM1_BRK
                DCD     Default_Handler            ; 25 TIM1_UP
                DCD     Default_Handler            ; 26 TIM1_TRG_COM
                DCD     Default_Handler            ; 27 TIM1_CC
                DCD     Default_Handler            ; 28 TIM2
                DCD     Default_Handler            ; 29 TIM3
                DCD     Default_Handler            ; 30 TIM4
                DCD     Default_Handler            ; 31 I2C1_EV
                DCD     Default_Handler            ; 32 I2C1_ER
                DCD     Default_Handler            ; 33 I2C2_EV
                DCD     Default_Handler            ; 34 I2C2_ER
                DCD     Default_Handler            ; 35 SPI1
                DCD     Default_Handler            ; 36 SPI2
                DCD     Default_Handler            ; 37 USART1
                DCD     Default_Handler            ; 38 USART2
                DCD     Default_Handler            ; 39 USART3
                DCD     Default_Handler            ; 40 EXTI15_10
                DCD     Default_Handler            ; 41 RTCAlarm
                DCD     Default_Handler            ; 42 USBWakeup
                DCD     Default_Handler            ; 43 TIM8_BRK
                DCD     Default_Handler            ; 44 TIM8_UP
                DCD     Default_Handler            ; 45 TIM8_TRG_COM
                DCD     Default_Handler            ; 46 TIM8_CC
                DCD     Default_Handler            ; 47 ADC3
                DCD     Default_Handler            ; 48 FSMC
                DCD     Default_Handler            ; 49 SDIO
                DCD     Default_Handler            ; 50 TIM5
                DCD     Default_Handler            ; 51 SPI3
                DCD     Default_Handler            ; 52 UART4
                DCD     Default_Handler            ; 53 UART5
                DCD     Default_Handler            ; 54 TIM6
                DCD     Default_Handler            ; 55 TIM7
                DCD     Default_Handler            ; 56 DMA2_CH1
                DCD     Default_Handler            ; 57 DMA2_CH2
                DCD     Default_Handler            ; 58 DMA2_CH3
                DCD     Default_Handler            ; 59 DMA2_CH4_5
__Vectors_End

__Vectors_Size  EQU  __Vectors_End - __Vectors

;------------------------ 代码段 ------------------------
                AREA    |.text|, CODE, READONLY

Reset_Handler   PROC
                EXPORT  Reset_Handler             [WEAK]
                IMPORT  SystemInit
                IMPORT  __main
                LDR     R0, =SystemInit
                BLX     R0
                LDR     R0, =__main
                BX      R0
                ENDP

NMI_Handler     PROC
                EXPORT  NMI_Handler               [WEAK]
                B       .
                ENDP
HardFault_Handler PROC
                EXPORT  HardFault_Handler         [WEAK]
                B       .
                ENDP
MemManage_Handler PROC
                EXPORT  MemManage_Handler         [WEAK]
                B       .
                ENDP
BusFault_Handler PROC
                EXPORT  BusFault_Handler          [WEAK]
                B       .
                ENDP
UsageFault_Handler PROC
                EXPORT  UsageFault_Handler        [WEAK]
                B       .
                ENDP
SVC_Handler     PROC
                EXPORT  SVC_Handler               [WEAK]
                B       .
                ENDP
DebugMon_Handler PROC
                EXPORT  DebugMon_Handler          [WEAK]
                B       .
                ENDP
PendSV_Handler  PROC
                EXPORT  PendSV_Handler            [WEAK]
                B       .
                ENDP
SysTick_Handler PROC
                EXPORT  SysTick_Handler           [WEAK]
                B       .
                ENDP

Default_Handler PROC
                EXPORT  Default_Handler           [WEAK]
                B       .
                ENDP

                ALIGN

;------------------------ 堆初始化（微库/标准库 C 运行时会调用） ------------------------
                IMPORT  __use_two_region_memory
                EXPORT  __user_initial_stackheap
__user_initial_stackheap
                LDR     R0, =  Heap_Mem
                LDR     R1, =(Stack_Mem + Stack_Size)
                LDR     R2, = (Heap_Mem +  Heap_Size)
                LDR     R3, = Stack_Mem
                BX      LR

                ALIGN
                END
