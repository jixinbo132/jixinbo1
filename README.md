# 野火指南者 · 一体化整合工程（FreeRTOS + 标准库）

原 FreeRTOS 工程（LED / BEEP / KEY / USART / DHT11）与分阶段例程（LCD 基础显示、
XPT2046 触摸、DHT11 显示、分屏）以及 **MPU-6050 计步**，
**合并为一个工程、一个烧录文件**。模块仍保持分层，但不再需要按阶段切换 hex。

## 唯一烧录文件

**`Output/KEY_LED_BEEP.hex`**（64,790 字节，已编译验证：0 错误 0 警告）

`Output` 顶层仅保留这一个 hex（历史阶段 hex 已移出，需要单独验证阶段时再去归档目录找
`Fire_P1_Basic` / `Fire_P2_Touch` / `Fire_P3_DHT11` / `Fire_P4_Split` / `Fire_P4_TPAD` /
`dht11_monitor`）。文件名 `KEY_LED_BEEP` 是 Keil 工程沿用名，**功能已不含蜂鸣器发声**。

## 蜂鸣器：彻底不响

`User/main.c` 顶部 `#define ENABLE_BEEP 0`，条件编译关闭了所有发声路径：

- 不创建 `Task_BEEP`、不创建蜂鸣器队列
- KEY2 不再翻转蜂鸣器（KEY2 改为纯粹的分屏切换）
- 串口命令 `3`/`4`（原蜂鸣器开/关）不再编译
- `BEEP_Init()` 仍调用，把 PA8 固定输出低，硬件上三极管不导通
- 虚拟按键反馈改为**无声的 LED 指示**，无任何声音代码

编译产物符号表中不存在 `Task_BEEP` / `BEEP_Toggle`，可确认蜂鸣器完全禁用。

## 功能与交互（全部在同一个固件里）

| 功能 | 操作 |
|---|---|
| LCD 基础显示 | ILI9341 上电即亮，显示英文/数字/中文标题（阶段1） |
| 电阻触摸 XPT2046 | GPIO 模拟 SPI 采集 X/Y 坐标，5 次平均滤波（阶段2） |
| 虚拟按键 `back` | 回到实时监测分屏，恢复温湿度采集 |
| 虚拟按键 `abort` | 暂停 DHT11 采样与画面自动刷新，显示 `ABORT: paused` |
| DHT11 温湿度 | 每 2 秒采样，大字温度/湿度 + 状态 + 采样次数（阶段3） |
| 双分屏 | 分屏0 实时监测／分屏1 历史最高最低 + 运行时间，**KEY2(PC13)** 切换（阶段4） |
| MPU-6050 计步 | 50Hz 采三轴加速度，动态阈值峰值检测；两个分屏常驻 `STEP:xxxxx` + `WALK`/`IDLE`，分屏1 另显示 `SPM` 步频 |
| 计步控制 | 串口命令 `5` 清零步数；`abort` 暂停计步采样，`back` 恢复；传感器掉线每 2s 自动重试 |
| 原有任务 | LED 跑马灯、KEY1 翻转 LED、USART 命令 `1`/`2` 控制 LED、串口打印温湿度 |

常驻虚拟按键位于屏幕底部 `y=255~305`，两个分屏共用；点击有 60ms 防抖和按下着色反馈。

**署名显示**：两个分屏的状态栏下沿（`y=232~248`）固定显示 `季新博`（白色 16×16 汉字）
+ `249051191015`（黄色 ASCII），每 500ms 全屏刷新后自动重绘，不会被擦掉；
`abort` 提示文字放在其右侧 `x=140`，互不遮挡。为此在 `font_cn` 字库追加了
`HZ_JI_NAME`(66)/`HZ_XIN`(67)/`HZ_BO`(68) 三个 16×16 点阵，**原有 66 个汉字索引不变**。
计步信息排在署名右侧 `x=140~228`（`STEP:` + 5 位步数 + `WALK`/`IDLE`）；
`abort` 提示改为放在蓝色标题栏右侧 `x=140,y=12`，不与署名/计步行重叠。

## 模块结构（Keil 分组 LCD）

```
User/lcd/
├── bsp_lcd.c/.h     ILI9341 FSMC 驱动、背光、画点/填充/延时
├── gfx.c/.h         ASCII 字符、数字、按钮绘制
├── font_5x7.c       5×7 ASCII 点阵
├── font_cn.c/.h     16×16 中文字库 + 16×32 大数字
├── bsp_touch.c/.h   XPT2046 电阻触摸（PE0/PE2/PE3/PD13/PE4）
├── bsp_tpad.c/.h    板载电容按键（PA0/TIM2_CH1，默认关闭）
├── bsp_mpu6050.c/.h MPU-6050 软件 I2C 驱动（PB6=SCL / PB7=SDA）
├── app_pedometer.c/.h 三轴加速度计步算法 + PEDO_Task（50Hz）
├── app_ui.c/.h      触摸采集、back/abort 命中与事件
├── app_monitor.c/.h 双分屏显示 + 统一任务 MONITOR_Task
└── app_config.h     模块开关（屏幕方向 / 触摸 / 分屏 / 电容按键 / 计步）
```

`FWLB` 分组含 `stm32f10x_fsmc.c`、`stm32f10x_tim.c`；`IncludePath` 已含 `..\..\User\lcd`。

### 开关（`User/lcd/app_config.h`）

| 宏 | 默认值 | 说明 |
|---|---|---|
| `USE_MONITOR` | 1 | 双分屏主界面 |
| `USE_TOUCH` | 1 | XPT2046 + 虚拟按键 |
| `USE_DHT11` / `USE_SPLIT` | 1 | 温湿度 / 分屏布局 |
| `LCD_LANDSCAPE` | 0 | 0 竖屏 240×320，1 横屏 320×240 |
| `USE_BEEP` | **恒 0** | 不允许提示音 |
| `USE_PEDOMETER` | 1 | MPU-6050 计步任务与显示（置 0 可完整剥离） |
| `USE_TPAD` | 0 | 电容按键拓展，与 KEY1(PA0) 硬件冲突 |

## 关键兼容设计

1. **DHT11 不重复读取**：数据由原 `Task_DHT11` 经 `MONITOR_SetSensor()` 推送，
   读取仍在临界区内；`abort` 时由 `MONITOR_IsAborted()` 让该任务跳过采样。
2. **不占用 SysTick**：显示时基用 `xTaskGetTickCount()`，DHT11 微秒延时用 DWT，
   触摸延时用软件空循环，均独立于被 FreeRTOS 占用的 SysTick。
3. **按键不冲突**：分屏切换直接读 PC13 电平做边沿检测，不读/清 EXTI 事件标志。
4. **硬件一处配置**：背光、FSMC、复位、屏幕方向全在 `bsp_lcd`；业务模块不碰寄存器。
5. **堆 20KB**：`FreeRTOSConfig.h` 中 `configTOTAL_HEAP_SIZE`（F103VE 有 64KB SRAM）。
6. **软件 I2C 不占外设/中断**：MPU6050 只用两个 GPIO + 空循环延时，不启用 I2C 外设、
   不进临界区（I2C 无时钟超时要求，被任务抢占只是拉长 SCL 电平），不影响串口与 DHT11；
   只有 `PEDO_Task` 访问该总线，天然互斥。与板载 AT24C02 共用 PB6/PB7，地址 0xD0 与
   0xA0 不同，互不干扰。

## 硬件

- 液晶：ILI9341，FSMC 8080 并口；背光 **PD12 低电平点亮**（`LCD_BL_ON()=GPIO_ResetBits`）
- 复位：PE1；DHT11：PE6（DATA 与 3V3 间 4.7kΩ 上拉）
- 电阻触摸：PE0=CLK、PE2=DIN、PE3=DOUT、PD13=CS#、PE4=PENIRQ（低电平表示按下）
- KEY1=PA0、KEY2=PC13 **高电平有效**（外部下拉，EXTI 上升沿）
- **MPU-6050（图中模块）**：VCC→3V3，GND→GND，SCL→PB6，SDA→PB7；
  AD0 悬空或接地（7 位地址 0x68 / 写 0xD0），INT、XDA、XCL 不用。
  SCL/SDA 需要上拉到 3V3（多数 GY-521 模块自带；若无，各加一只 4.7kΩ）。
  板载 EEPROM 挂在同一对引脚上，无需断开。

### 计步算法（`app_pedometer.c`）

50Hz 读三轴加速度（±2g，16384 LSB/g）→ 整数开方求合成幅值（mg）→ 基线低通
`base += (mag-base)/8` 去掉重力 → 每秒用动态分量峰谷差更新阈值（60~350mg）→
局部峰值 + 250ms 最小步间隔 + 连续 3 峰确认才计步（第 3 峰补记 3 步），
由峰间隔换算步频 SPM，3s 无新步判为 `IDLE`。手握模块有节奏上下/前后晃动即可演示。

## 编译与下载

- Keil MDK 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`，Build 即可。
- 程序规模：Code=17160 / RO=5600 / RW=256 / ZI=21728（含计步模块）。
- 下载 `Output/KEY_LED_BEEP.hex`，BOOT0 跳线拨回 0（FLASH 启动）。

## 常见问题

- **背光不亮**：确认 `bsp_lcd.h` 的 `LCD_BL_ON()` 为 `GPIO_ResetBits`（低电平点亮）。
  历史版本曾错写成高电平导致黑屏；若仍不亮按任务书提示更换开发板排除硬件故障。
- **白屏/花屏**：调 `bsp_lcd.c` 中 `0x36` 的 MADCTL 值（0x08/0x28/0x68/0x88 试）。
- **触摸坐标不准/方向反**：改 `bsp_touch.c` 的 `s_cal`（`swap_xy`/`invert_x`/`invert_y`
  及 `x_min/x_max/y_min/y_max`）。
- **一直显示"异常"**：确认 DHT11 接 PE6、有 4.7kΩ 上拉、上电已过 2 秒稳定期。
- **想启用电容按键**：PA0 与 KEY1 冲突，需把 `bsp_key.c` 中 KEY1 的 EXTI 配置去掉，
  再将 `app_config.h` 的 `USE_TPAD` 设为 1；上电标定时手指请离开焊盘。
- **显示 `MPU6050 N/A` / 步数不涨**：确认 VCC=3V3、SCL=PB6、SDA=PB7、AD0 悬空或接地；
  用万用表量 SCL/SDA 空闲应为高电平，若为低需补 4.7kΩ 上拉。插好后 2s 内自动重试恢复。
- **步数偏少/偏多**：改 `app_pedometer.c` 的 `PEDO_THR_MIN`（灵敏度下限）、
  `PEDO_MIN_STEP_MS`（两步最小间隔）；连续 3 峰确认是为抑制单次晃动误计。
