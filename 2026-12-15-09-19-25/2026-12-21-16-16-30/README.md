# 野火指南者 · LCD / XPT2046 触摸 / DHT11 分阶段例程

目标板：**野火「指南者」STM32F103VET6**（原理图为 `野火_指南者原理图_2020-05-06.pdf`）。

本工程按任务阶段组织代码，每个阶段都是独立可编译的宏开关，便于逐步验证。

## ★★ 重要：背光极性已修正（屏幕不亮的根因）

野火指南者官方硬件定义：**背光 PD12 为低电平点亮**（见官方 LCD 例程 `ILI9341_BK_PIN`）。
本工程与 `D:\12345\Demo_Code` 根工程原先都错写成高电平点亮（`LCD_BL_ON()` 用了 SetBits），
导致 `LCD_Init()` 最后一步实际把背光关掉——**这就是屏幕一直不亮的真正原因，不是硬件故障**。
现已统一改为：`LCD_BL_ON() = GPIO_ResetBits`（拉低点亮）、`LCD_BL_OFF() = GPIO_SetBits`。
改动文件：两处 `bsp_lcd.h`（本工程 `Firmware/inc/` 与根工程 `User/lcd/`）。
> 若下载后仍不亮，再考虑更换开发板排除硬件故障（任务书排查提示）。

## ★ 按任务书分阶段交付（已全部编译 0 错误 0 警告）

`阶段hex/` 目录下是 5 个可直接烧录的 hex，逐一对应任务书阶段：

| 阶段 | 烧录文件 | 功能 | 完成标志 |
|---|---|---|---|
| 阶段1 | `Fire_P1_Basic.hex` | ILI9341 点亮，显示 `ABCD 1234` / `Fire Navigator` / 滚动计数 | 屏幕稳定显示英文与数字 |
| 阶段2 | `Fire_P2_Touch.hex` | XPT2046 采集坐标，绘制 `back`/`abort` 虚拟按键，点击有动作 | 点击按键有对应动作 |
| 阶段3 | `Fire_P3_DHT11.hex` | 在阶段2基础上加 PE6 的 DHT11 温湿度显示 | 屏幕实时显示温湿度 |
| 阶段4 | `Fire_P4_Split.hex` | 分屏布局：上部信息区、下部按键区 | 分区显示不重叠 |
| 拓展 | `Fire_P4_TPAD.hex` | 阶段4 + PA0 电容按键（短按 back / 长按 abort） | 触摸焊盘触发功能 |

对应工程在 `Project/RVMDK（uv4）/Phase_*.uvprojx`，由 `tools/make_phase_projects.py` 生成
（改阶段宏后重新运行脚本并编译即可）。Task1~4 无需中文，字库仅 ASCII 32~126，符合要求。

## ★ 两种运行模式（原工程 + 新模块，已统一为一套模块化工程）

新工程（温湿度双分屏 + 中文字库）已作为**独立模块**接入本工程，两套功能共存于同一套源码，
通过 `Firmware/inc/app_config.h` 的 `USE_MONITOR` 宏切换，互不影响：

| 模式 | `USE_MONITOR` | 编译工程 | 烧录文件 | 功能 |
|---|---|---|---|---|
| **原工程模式** | 0（默认） | `iSO-STM32.uvprojx` | `Fire_Navigator_P4.hex` | 原有 Phase1~4 分阶段演示、触摸、电容按键（行为与整合前完全一致） |
| **温湿度双分屏模块** | 1 | `iSO-STM32_Monitor.uvprojx` | `TH_Monitor.hex` | 中文字库 + 温湿度双分屏，KEY2(PC13) 切换：分屏1 实时监测 / 分屏2 数据统计 |

两种模式都已用 Keil MDK5 真机编译通过（**0 错误 0 警告**）。

**模块化分层**（新功能不改动任何原有模块）：
- `Firmware/inc/font_cn.h`、`src/font_cn.c` —— 中文字库模块（16×16 汉字 + 16×32 大数字，来自独立工程）
- `Firmware/inc/app_monitor.h`、`src/app_monitor.c` —— 温湿度双分屏模块（只调用原有 `bsp_lcd`/`gfx`/`bsp_dht11`/`app_ui` API）
- `Libraries/` —— 标准库 CMSIS + FWlib（已复制进工程，**自包含，不依赖临时目录**）

**冲突统一说明**：背光、FSMC、复位、屏幕方向等硬件配置全部由原工程 `LCD_Init()` 一处管理，
新模块不再重复配置（避免了"两个工程背光极性相反、FSMC 时钟位错误"等问题）。时基统一用原工程的
`UI_Millis()`，不额外占用 SysTick。屏幕方向由 `app_config.h` 的 `LCD_LANDSCAPE` 统一控制，
模块布局按 `LCD_WIDTH/LCD_HEIGHT` 自适应。

> 两个 uvprojx 工程文件在 `Project/RVMDK（uv4）/` 下；修改宏配置后可运行 `tools/make_projects.py` 重新生成。
> 若只需改默认模式，直接编辑 `app_config.h` 的 `USE_MONITOR` 后重新编译对应工程即可。

## 阶段一览（原工程模式）

| 阶段 | 宏配置 | 内容 | 完成标志 |
| --- | --- | --- | --- |
| 1 | `DEMO_PHASE 1` | FSMC 驱动 ILI9341，点亮屏幕，显示 ASCII 字符/数字（如 `ABCD`、`Fire Demo`） | 屏幕稳定显示英文与数字 |
| 2 | `DEMO_PHASE 2` | XPT2046 电阻触摸驱动，采集坐标；绘制 `back`、`abort` 虚拟按键并响应点击 | 点击按键有对应动作 |
| 3 | `DEMO_PHASE 3` | 在阶段 2 基础上加入 PE6 的 DHT11 温湿度采集与显示 | 屏幕实时显示温湿度 |
| 4 | `DEMO_PHASE 4` | 分屏布局：上部信息区、下部按键区 | 分区显示不重叠 |
| 拓展 | `USE_TPAD 1` | PA0 电容按键（TIM2 输入捕获）映射到 back/abort | 触摸电容焊盘触发功能 |

修改 `Firmware/inc/app_config.h` 中的 `DEMO_PHASE` 即可切换阶段（阶段 3/4 自动包含前一阶段功能）。

## 目录结构

```
Firmware/
├── inc/
│   ├── app_config.h   # 阶段与功能宏开关（从这里开始改）
│   ├── bsp_lcd.h      # ILI9341 FSMC 底层 + 绘图 API
│   ├── gfx.h          # 字符/字符串、按钮等高级绘图
│   ├── bsp_touch.h    # XPT2046 触摸
│   ├── bsp_dht11.h    # DHT11
│   ├── bsp_tpad.h     # PA0 电容按键
│   ├── bsp_led.h      # RGB LED / BEEP 反馈
│   ├── app_ui.h       # 虚拟按键与分屏界面逻辑
│   ├── font_cn.h      # 【新模块】中文字库索引宏
│   └── app_monitor.h  # 【新模块】温湿度双分屏接口
└── src/
    ├── main.c         # 主流程，按 USE_MONITOR 分两大模式
    ├── bsp_lcd.c
    ├── gfx.c
    ├── font_5x7.c     # 5×7 ASCII 点阵字库
    ├── bsp_touch.c
    ├── bsp_dht11.c
    ├── bsp_tpad.c
    ├── bsp_led.c
    ├── app_ui.c
    ├── font_cn.c      # 【新模块】中文字库数据
    └── app_monitor.c  # 【新模块】温湿度双分屏逻辑
Libraries/             # 【新增】标准库（自包含）
├── CMSIS/             # core_cm3 / stm32f10x.h / system / startup
└── FWlib/             # 标准外设库 src + inc
User/                  # 【新增】conf.h / it.c / it.h
Project/RVMDK（uv4）/  # 两份 Keil 工程
├── iSO-STM32.uvprojx          # 原工程模式
└── iSO-STM32_Monitor.uvprojx  # 双分屏模块模式
tools/make_projects.py # 工程文件生成脚本
Doc/
└── 硬件引脚说明.md    # 从原理图提取的完整引脚映射
```

## 已编译好的烧录文件

`Fire_Navigator_Phase4.hex`（工作区根目录）是**可直接烧录**的 Intel HEX 文件：

- 编译配置：`DEMO_PHASE=4`、`USE_TPAD=0`、`USE_BEEP=0`（LCD + 触摸按键 + DHT11 + 分屏；电容按键与蜂鸣器均关闭）
- Keil MDK5 / ARMCC 5.05 编译，**0 错误 0 警告**
- 程序大小：Code 5820 B + RO-data 812 B + RW-data 32 B，ZI-data 1120 B
- 起始地址 `0x08000000`，420 条记录校验和全部通过
- 用 FlyMcu / ST-Link Utility / J-Flash 等工具烧录到 STM32F103VET6 即可

> 若需要其他阶段（例如先只验证 Phase 1 点屏），把 `app_config.h` 的 `DEMO_PHASE` 改小后重新编译即可。

## 编译与烧录

1. 用 Keil MDK5 打开野火官方「指南者」工程模板（标准库版，含 `STM32F10x_StdPeriph_Driver`）。
2. 把 `Firmware/src` 下所有 `.c` 加入工程 `User` 组，`Firmware/inc` 加入 Include Path。
3. 确认 `stm32f10x_conf.h` 中已启用 `fsmc`、`gpio`、`rcc`、`tim`、`misc`（本工程未用硬件 SPI，触摸用 GPIO 模拟）。
4. 选择芯片 **STM32F103VE**，编译下载。
5. 上电后若屏幕无显示，先检查 PD12 背光与 PE1 复位；必要时**更换开发板**排除硬件故障。

## 关键实现说明

- **LCD**：FSMC Bank1 NE1，16 位数据宽度，A16 作 RS。命令地址 `0x60000000`，数据地址 `0x60020000`。
- **触摸**：XPT2046 接在 PE0(CLK)/PE2(DIN)/PE3(DOUT)/PD13(CS)/PE4(PENIRQ)，用软件 SPI 读取 X、Y 通道各 12 位值；5 次采样均值滤波。坐标校准参数（`x_min/x_max/y_min/y_max` 与翻转标志）在 `bsp_touch.c` 的 `s_cal` 结构体中，若触摸方向或边界不准可直接修改，或用 `Touch_SetCal()` 在运行时写入。
- **虚拟按键**：`back` 点击后清空信息区回到主界面；`abort` 点击后停止 DHT11 轮询并点亮红色 LED。两者都有按下着色反馈和防抖（≥60ms）。
- **DHT11**：PE6 单总线，读 5 字节并校验和；每 2 秒刷新一次，失败显示 `DHT11 ERROR`。
- **电容按键**：PA0 通过 TIM2_CH1 输入捕获测量 RC 充电时间，短按映射 back，长按映射 abort。

## 已知限制

- 字库仅含 ASCII 32~126，不显示中文（符合任务要求）。
- 触摸校准系数在全局结构体中，掉电后恢复默认值（可扩展写入板载 AT24C02 / SPI Flash）。
- 分屏默认按 320×240 竖屏布局；若使用 5 寸横屏，请调整 `app_ui.h` 中的区域宏。
