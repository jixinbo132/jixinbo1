# 物联网节点：STM32 + ESP8266 + MQTT

把现有 FreeRTOS 工程扩展成一个 MQTT 物联网终端：**每 2 秒把 DHT11 温湿度发布到 broker，远程发消息可控制板载 RGB LED**。MQTT 3.1.1 协议栈由本模块自行实现，不依赖 lwIP，也不需要给 MCU 移植 TCP/IP 协议栈——TCP 由 ESP8266 的 AT 固件承担，MCU 只收发裸字节流。

## 一、接线（依据《野火_指南者原理图_2020-05-06.pdf》第 4 页）

板子已预留 `WIFI ESP8266方案 串口透传` 接口，原理图注明该方案"定位于物联网，主要用于传输温湿度等小数据量，每次 200 字节稳定不丢包"。

| ESP8266 引脚 | STM32 引脚 | 说明 |
|---|---|---|
| URXD | **PB10**（USART3_TX） | 模块的接收脚接 MCU 发送脚 |
| UTXD | **PB11**（USART3_RX） | 模块的发送脚接 MCU 接收脚 |
| CH_PD / EN | **PB8** | 芯片使能，高电平有效，程序上电即拉高 |
| RST | **PB9** | 复位，程序每次连接前做一次硬复位 |
| VCC | 3V3 | **必须 3.3V，不能接 5V** |
| GND | GND | 共地 |

- 原理图中 `J3/J8/J9/J10` 组合的 2x4P 排针，**9/10/11/12 号跳帽默认短接**才把 USART3 连到 WiFi 接口，使用前确认跳帽在位。
- 串口参数：USART3，**115200 / 8N1**，无硬件流控。
- ESP8266 发射瞬间峰值电流可达 300mA 以上，若出现反复掉线，优先怀疑供电；建议给模块单独供 3.3V 并保证共地。
- 只支持 **2.4GHz** WiFi，不能用 5GHz 或需要网页认证的校园网/酒店网络。

## 二、需要修改的配置

全部集中在 `User/mqtt/mqtt_config.h`，**改完必须重新编译烧录**：

| 宏 | 默认值 | 说明 |
|---|---|---|
| `WIFI_SSID` / `WIFI_PASSWORD` | `iQOO Neo9` / `12345678` | 当前填的是手机热点，换成别的网络时改这里 |
| `MQTT_BROKER_HOST` | `broker.emqx.io` | 公共测试 broker；也可填电脑/服务器的 IP |
| `MQTT_BROKER_PORT` | 1883 | 非加密 MQTT 端口 |
| `MQTT_CLIENT_ID` | `stm32f103_guide_01` | 同一 broker 下必须唯一 |
| `MQTT_KEEPALIVE_S` | 60 | 心跳周期，程序在 2/3 周期处发 PINGREQ |
| `MQTT_TOPIC_*` | `guide/dht11` 等 | 主题前缀可按需统一改名 |

若用本机搭建 broker：安装 Mosquitto，配置监听 1883 并允许局域网访问，然后把 `MQTT_BROKER_HOST` 改成电脑的局域网 IP，确保手机/ESP8266 与电脑在同一网段。

**当前为手机热点场景**（iQOO Neo9，2.4GHz / WPA2 PSK / 密码 12345678），两种 broker 取其一：

- 用公共 `broker.emqx.io`：手机必须开着移动数据让热点能上外网，PC 侧订阅也走外网。
- 用电脑跑 Mosquitto：电脑也连上这个热点，把 `MQTT_BROKER_HOST` 改成电脑在热点网段的 IP（手机热点下常见 `192.168.43.x` 或 `192.168.137.x`，以 `ipconfig` 为准），手机不开移动数据也能用。

**建议关闭热点的「支持 Wi-Fi 6 技术标准」开关**：截图里该开关是打开的，其下方提示部分旧设备不兼容 802.11ax 可能连不上；ESP8266 只支持 802.11 b/g/n，关掉后兼容性最好。AP 频段保持 2.4 GHz、安全性保持 WPA2 PSK，这两项本就符合要求。

## 三、主题与消息

| 主题 | 方向 | 内容 |
|---|---|---|
| `guide/dht11` | 设备 → 云端 | JSON：`{"temp":25.3,"humi":52.1}`，每 2 秒一次 |
| `guide/status` | 设备 → 云端 | 连上 broker 时发 `online` |
| `guide/led` | 云端 → 设备 | `on` 启动红绿蓝 500ms 循环 / `off` 全灭 / `toggle` 翻转 |

下行命令最终投递到 LED 任务的 `qLed` 队列，与串口命令 `1`/`2`、KEY1 按键走的是同一条执行路径。

## 四、程序结构

```
User/mqtt/
├── mqtt_config.h      WiFi、broker、主题配置
├── bsp_esp8266.c/.h   USART3 中断环形缓冲 + AT 指令 + 透传
├── mqtt_packet.c/.h   MQTT 3.1.1 报文编解码（CONNECT/PUBLISH/SUBSCRIBE/PINGREQ）
├── app_mqtt.c/.h      MQTT_Task：连接、心跳、重连、发布、命令下发
└── README.md          本文档
```

**连接流程**：硬件复位 → `AT` → `ATE0` → `AT+CWMODE=1` → `AT+RST` → `AT+CWJAP` → `AT+CIPMUX=0` → `AT+CIPMODE=1`（透传）→ `AT+CIPSTART="TCP",host,1883` → `AT+CIPSEND` → 进入裸字节流 → 发 MQTT CONNECT → 等 CONNACK → SUBSCRIBE `guide/led` → 上线。

**任务划分**：`MQTT_Task` 优先级 2、栈 512 words；DHT11 任务只调用 `MQTT_SetSensor()` 把数据放进缓存，不阻塞在串口发送上；USART3 中断只往环形缓冲写字节，不调用任何 RTOS API（NVIC 优先级 6，低于 `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`）。掉线后 3 秒重试，90 秒无任何下行报文判定断链并重连。

**协议范围**：MQTT 3.1.1、QoS0、Clean Session、无遗嘱/无认证/无 TLS。报文含 `0x00` 字节，因此全程按长度处理，没有用字符串函数收发 MQTT 数据。

## 五、PC 端调试

`D:/12345/Demo_Code/mqtt_demo.py` 提供订阅与发布两种用法（需 `pip install paho-mqtt`）：

```bash
python mqtt_demo.py --host broker.emqx.io --watch     # 持续打印温湿度
python mqtt_demo.py --host broker.emqx.io --cmd on    # 远程开 LED
python mqtt_demo.py --host broker.emqx.io --cmd off   # 远程关 LED
```

也可以用图形工具 **MQTTX**：新建连接填 `broker.emqx.io:1883`，订阅 `guide/#`，在 `guide/led` 主题发 `on`/`off`/`toggle` 观察板子反应。

## 六、调试要点

1. **先看 USART1**：板载 CH340 的串口助手仍会打印 `Temp: xx.x C, Humi: xx.x %RH`。有这行说明 DHT11 与 FreeRTOS 正常，问题只在网络侧。
2. **确认 AT 交互**：把 USB-TTL 的 RX 临时接到 PB10 或 PB11 监听，正常应依次看到 `AT`、`AT+CWJAP`、返回 `WIFI GOT IP`、`CONNECT`、`>`。停在 `AT` 无响应，多半是跳帽没短接、波特率不符（有些模块出厂 9600）或 EN/RST 电平不对。
3. **卡在 `WIFI GOT IP`**：检查 SSID/密码、是否 2.4G、路由器是否开启了 MAC 过滤。ESP8266 只做 Station，不支持网页认证。用手机热点时先关「支持 Wi-Fi 6 技术标准」，并确认热点允许新设备接入、没有设备数限制。
4. **连上 broker 但收不到数据**：用 MQTTX 订阅 `guide/#` 交叉验证；域名连接依赖 ESP8266 的 DNS，若失败可把 `MQTT_BROKER_HOST` 换成 IP。
5. **LED 不响应远程命令**：确认消息发到了 `guide/led` 且载荷恰好是 `on`/`off`/`toggle`（程序容忍尾部空格和回车，但不做模糊匹配）；同时可用串口命令 `1`/`2` 验证 LED 任务本身是否正常。
6. **频繁掉线重连**：优先排查 3.3V 供电与 WiFi 信号；其次确认 `MQTT_CLIENT_ID` 没有被别的客户端占用（MQTT 协议下重复 ID 会互相踢下线）。
7. 源码为 **GBK 编码**，与工程其它文件一致，Keil 打开中文注释正常；用其它编辑器打开若乱码，请按 GBK 读取。

## 七、编译与烧录

Keil MDK 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx` 直接 Build：0 Error / 0 Warning，
Code=20588 / RO=5600 / RW=284 / ZI=22236，输出 `Output/KEY_LED_BEEP.hex`（74510 字节）。
BOOT0 跳线拨回 0（FLASH 启动）后用 FlyMcu 走串口或 ST-LINK 下载。
