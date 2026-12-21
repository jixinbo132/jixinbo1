# 野火指南者 · 液晶屏温湿度监测（双分屏）

用 SysTick 精准时基驱动 DHT11，在 ILI9341 液晶屏上显示温湿度，KEY1 可切换「实时监测 / 数据统计」两个分屏。纯寄存器开发，不依赖标准库/HAL。

---

## 一、硬件确认（依据原理图）

| 模块 | 芯片/接口 | 板级连接 |
|---|---|---|
| MCU | STM32F103VET6（144 脚，大容量） | 外部 8MHz 晶振，PLL×9 → 72MHz |
| 液晶屏 | ILI9341，320×240，FSMC 8080 并口 | CS=PD7(NE1)、RS=PD11(A16)、WR=PD5、RD=PD4；数据线 D0/D1=PD14/PD15、D2/D3=PD0/PD1、D4~D12=PE7~PE15、D13~D15=PD8~PD10 |
| 背光 | LCD_BK = **PD12** | **低电平点亮**，程序在 `SystemInit` 第一条语句即拉低 → 上电常亮，不做任何亮灭控制 |
| 复位 | LCD_RST = **PE1** | 拉低 1ms 再拉高、等待 30ms 后立即发初始化序列（为加快上电点亮已从 20ms+150ms+50ms 压短；保留 `0x11` 退出睡眠后的 120ms 以保证显示稳定） |

> **重要**：`GPIOD->CRH` 中 PD8~PD15 的位偏移为 `(引脚号-8)*4`（如 PD12 = bit16）。若写成 `引脚号*4` 会超出 32 位寄存器导致配置无效、背光不亮——本版本已修正。
| 温湿度 | DHT11（单总线） | 数据脚 **PE6**，板载接口默认未焊传感器，需外接 |
| 按键 | KEY1 = PA0，KEY2 = PC13 | 按下为低电平（经 4.7kΩ 上拉到 3V3） |

> DHT11 传感器需自行接到板上的 DHT11/DS18B20 接口（U16）：1 脚 VDD→3V3、2 脚 DATA→PE6、4 脚 GND。若用独立模块，DATA 与 3V3 之间需接 4.7kΩ 上拉电阻。

---

## 二、功能说明

- **分屏 1 · 实时监测**：大字号显示当前温度（红）与湿度（青），底部状态栏显示传感器「正常/异常」和累计采样次数。
- **分屏 2 · 数据统计**：显示历史最高/最低温度与湿度，以及运行时长。
- **KEY1（PA0）**：按下切换两个分屏。
- **采集周期**：每 2 秒读取一次（DHT11 手册要求采样间隔 ≥ 2s）。上电后立即显示温湿度主界面（初值 0.0），不显示开机画面、不阻塞等待；2 秒后（传感器稳定）自动填入真实数据。
- **校验**：40bit 数据按手册做校验和校验，失败时状态栏显示「异常」并保留上次有效数据。

---

## 三、Keil MDK 工程配置

1. 打开 Keil µVision5 → `Project → New µVision Project`，器件选择 **STM32F103VE**。
2. 若弹出 Manage Run-Time Environment，勾选 **CMSIS → CORE**（提供启动文件 `startup_stm32f10x_hd.s` 与 `system_stm32f10x.c`），本工程已自带 `system_stm32f10x.c`，可取消重复添加。
3. 把以下源文件加入工程对应分组：

   ```
   User/    main.c   system_stm32f10x.c   startup_stm32f10x_hd.s
   BSP/     systick.c   dht11.c   key.c   lcd.c   app.c   font.c
   ```

   > 本工程自带启动文件 `startup_stm32f10x_hd.s`，若 Keil 已通过 Pack 添加了启动文件，二选一，不要重复。

4. `Options for Target → C/C++ → Include Paths` 添加：`Project\Inc`。
5. 编译选项：C99，优化等级 -O2 即可；**不使用微库（MicroLIB）也无妨**，本工程未用 printf。
6. 若不用 Keil 的自动内存布局，可在 `Linker` 选项里指定本工程自带的分散加载文件 `Project\User\stm32f10x.sct`（Flash 512K / SRAM 64K）。
7. 下载（SWD/JTAG）到开发板，复位运行。

> 已在 Keil MDK（armcc，Cortex-M3）下完整编译、汇编、链接验证通过，并生成了可直接烧录的
> `Project\Out\dht11_monitor.hex` 与 `dht11_monitor.bin`。也可用 Keil 的烧录工具直接下载这两个文件。

> 本项目寄存器定义写在 `Project/Inc/stm32f10x.h` 中，若你的工程已包含 ST 标准库的 `stm32f10x.h`，**不要同时添加两者**，二选一即可。

---

## 四、文件结构

```
Project/
├── Inc/
│   ├── stm32f10x.h    寄存器定义（RCC/GPIO/FSMC/SysTick/NVIC 等）
│   ├── systick.h      1ms 时基 + us 延时
│   ├── dht11.h        DHT11 数据定义
│   ├── key.h          按键接口
│   ├── lcd.h          ILI9341 绘图与显示接口
│   ├── app.h          应用数据接口
│   └── font.h         字库声明 + 汉字索引宏（自动生成）
├── BSP/
│   ├── systick.c      SysTick 中断累加 + 微秒延时
│   ├── dht11.c        单总线时序（严格按手册）
│   ├── key.c          按键消抖
│   ├── lcd.c          FSMC + ILI9341 初始化、绘图、字符显示
│   ├── app.c          两个分屏的显示逻辑
│   └── font.c         点阵字模数据（自动生成）
└── User/
    ├── main.c         主循环：采集 / 切换 / 刷新
    └── system_stm32f10x.c  时钟初始化 72MHz
tools/
└── gen_font.py        字库生成脚本（改界面文字时可用）
```

---

## 五、常见问题

1. **屏幕不亮 / 白屏 / 无内容**：本程序已修正所有已知的底层配置错误，重点是 **FSMC 时钟使能位（bit8）**——之前误写成 bit6（CRCEN），导致 FSMC 从未开启、屏幕永远无内容。本版本已修正。仍有问题时依次检查：
   - **确认下载的是最新 `Out/dht11_monitor.hex`**（旧版本 FSMC 时钟错误，必然无显示）；
   - 用烧录工具**直接加载 hex** 下载（不要用 Output 目录里那个无关的旧 Keil 工程）；下载完把 **BOOT0 跳线拨回 0**（否则程序不运行）；
   - 用万用表量 PD12 是否为低电平（背光亮）→ 若不是，说明程序没跑起来（查晶振/复位/下载）；
   - 液晶是否是 ILI9341 且正确插在 FSMC 接口（JP8），排针有没有插反/接触不良；
   - 若背光亮但白屏/黑屏无内容，调 `lcd.c` 中 0x36 寄存器的值（0x60/0x28/0x68/0xE0 试）。
2. **显示方向的颜色不对**：`lcd.c` 中 `ILI9341_InitSeq()` 的 `0x36` 寄存器写入值 `0x60` 控制横屏与 RGB 顺序，可尝试 `0x28 / 0x68 / 0xE0` 等组合。
3. **一直显示「异常」**：检查 DHT11 是否接在 PE6、是否有 4.7kΩ 上拉、接线是否超过 100cm；用示波器看 PE6 是否有 20ms 起始低电平。
4. **按键无反应**：确认 KEY1 接 PA0；若你的板子按键为高电平有效，把 `key.c` 中 `KEY1_READ()==0` 改为 `==1`。
5. **改显示的汉字**：编辑 `tools/gen_font.py` 顶部的 `HZ` 列表，运行 `python tools/gen_font.py` 重新生成 `font.h` / `font.c`。
