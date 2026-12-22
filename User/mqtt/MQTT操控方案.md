# MQTT 操控方案（野火指南者 STM32F103 + ESP8266）

目标：用任意 MQTT 客户端远程查看板子温湿度、控制板载 RGB LED。固件已编译完成，本方案只讲「怎么连、怎么控、怎么验」。

---

## 一、当前能操控什么

| 主题 | 方向 | 载荷 / 内容 | 效果 |
|---|---|---|---|
| `guide/led` | 云端 → 设备 | `on` | 启动红绿蓝 500ms 循环 |
| `guide/led` | 云端 → 设备 | `off` | RGB 全灭 |
| `guide/led` | 云端 → 设备 | `toggle` | 在亮/灭之间翻转 |
| `guide/dht11` | 设备 → 云端 | `{"temp":25.3,"humi":52.1}` | 每 2 秒自动上报 |
| `guide/status` | 设备 → 云端 | `online` | 连上 broker 时发一次 |

**协议约束**（由固件实现决定，操控时必须遵守）：

- MQTT 3.1.1、**QoS0**、Clean Session、**无用户名密码、无 TLS**、端口 1883。
- 主题与载荷**精确匹配、大小写敏感**；载荷容忍尾部空格和回车换行，但 `ON`、`on `（尾部空格除外）、`led on` 都不认。
- `MQTT_CLIENT_ID` = `stm32f103_guide_01`，同一 broker 下不能有第二个相同 ID 的客户端，否则互相踢下线。
- keepalive 60s，程序在 2/3 周期发 PINGREQ；90s 无任何下行报文判定掉链并自动重连（3 秒重试）。
- 下行命令最终投递到 LED 任务的 `qLed` 队列，和串口命令 `1`/`2`、KEY1 按键**走同一条执行路径**，所以三种操控方式效果完全一致。

**能力边界**：蜂鸣器当前在 `main.c` 中 `ENABLE_BEEP = 0`，任务未创建、队列未建立，**MQTT 无法控制蜂鸣器**。第七节给出纳入方案。

---

## 二、网络拓扑与 broker 选择

```
手机热点 iQOO Neo9 (2.4GHz / WPA2 PSK)
   ├── ESP8266 ── USART3 ── STM32 ── DHT11 / RGB LED
   ├── PC（订阅 + 发命令，可选同时跑 broker）
   └── （可选）移动数据 → 公网 broker.emqx.io
```

三种部署方式，按场景选：

| 方式 | broker 地址 | 优点 | 前提 |
|---|---|---|---|
| A. 公共 broker（最快验证） | `broker.emqx.io` | 零配置，PC 在任何网络都能控 | **手机必须开移动数据**让热点能上外网；依赖 ESP8266 的 DNS |
| B. 本机 Mosquitto（推荐，离线可跑） | PC 在热点网段的 IP，如 `192.168.43.25` | 不依赖外网、不走 DNS、可抓包、最稳 | PC 也连上该热点；改配置后**需重新编译烧录** |
| C. 家里路由器 + 公共 broker | `broker.emqx.io` | 无需手机热点 | 把 `mqtt_config.h` 的 SSID/密码换成路由器，重编译 |

**最省事是 A + 第九节手机控制面板**（零部署，PC 不用装任何东西）；若不想依赖外网或要抓包排查，再选 B。

配置 B 的操作（本机 Mosquitto 方案；**本机此前装过又已卸载，需要时再装**）：

1. PC 连上 `iQOO Neo9` 热点，命令行 `ipconfig` 查「无线局域网适配器 WLAN」的 IPv4 地址。
2. 安装 [Mosquitto](https://mosquitto.org/download/)（会注册 Windows 服务 `mosquitto`），
   默认只监听 `127.0.0.1`；在 `mosquitto.conf` 末尾追加 `listener 1883` +
   `allow_anonymous true`，重启服务并放行防火墙 TCP 1883 入站。
3. 把该 IPv4 填进 `User/mqtt/mqtt_config.h` 的 `MQTT_BROKER_HOST`，重新 Build 并烧录。
4. PC 侧所有工具的 `--host` 也填该 IP（PC 本机可用 `127.0.0.1`）。

> **不想在 PC 上装 broker**：用第九节的手机控制面板，走公共 broker 即可。

> 无论哪种方式，都建议先关掉热点的「支持 Wi-Fi 6 技术标准」开关，ESP8266 只支持 802.11 b/g/n。

---

## 三、四种操控入口

### 1）命令行脚本（工程自带，最简）

```bash
pip install paho-mqtt
cd D:/12345/Demo_Code

python mqtt_demo.py --watch                      # 持续打印温湿度
python mqtt_demo.py --cmd on                     # 开灯
python mqtt_demo.py --cmd off                    # 关灯
python mqtt_demo.py --cmd toggle                  # 翻转
python mqtt_demo.py --host 192.168.43.25 --watch # 方式 B 指定本机 broker
```

脚本订阅 `guide/#`，所以温湿度、上线状态、以及发出去的命令回显都能看到，适合做第一步验证。

### 2）MQTTX（图形界面，最直观）

新建连接：Name 随意、Host 填 broker 地址、Port `1883`、**不填用户名密码**、MQTT Version 选 `3.1.1`、Clean Session 开。
连上后订阅 `guide/#`，然后在下方发布区填 Topic `guide/led`、Payload `on`（QoS 0），点发送即可看到板子 LED 开始红绿蓝循环。

### 3）mosquitto_pub / mosquitto_sub（可脚本化、可做自动化）

```bash
mosquitto_sub -h broker.emqx.io -t "guide/#" -v        # 看全部消息
mosquitto_pub -h broker.emqx.io -t guide/led -m on      # 开
mosquitto_pub -h broker.emqx.io -t guide/led -m off      # 灭
mosquitto_pub -h broker.emqx.io -t guide/led -m toggle   # 翻转
```

用 `-h <PC热点IP>` 即切换成方式 B。适合写成批处理或接入 Home Assistant / Node-RED。

### 4）手机 App（脱离电脑）

安卓装 **IoT MQTT Panel** 或 **MQTT Dash**：填同样的 broker/端口，加一个 Switch 控件绑定 `guide/led`，On 值填 `on`、Off 值填 `off`；再加一个 Text/Chart 控件订阅 `guide/dht11` 看温湿度。手机连着热点时即可直接操控，不需要 PC。

---

## 四、从烧录到验证的操作流程

1. **硬件**：ESP8266 装到板载 WIFI 接口，跳帽 9/10/11/12 短接，VCC 3.3V（**绝不能 5V**），GND 共地；DHT11 DATA→PE6 并接 4.7kΩ 上拉到 3.3V。
2. **烧录** `Output/KEY_LED_BEEP.hex`（74510 字节）：BOOT0 拨回 0，用 FlyMcu 走串口或 ST-LINK 下载，复位。
3. **看本地串口**：USART1（115200/8N1，板载 CH340）应每 2 秒打印 `Temp: xx.x C, Humi: xx.x %RH`。有这行 = MCU、FreeRTOS、DHT11 全正常，后面只需排查网络。
4. **确认联网**：USART1 无 MQTT 日志，需要把 USB-TTL 的 RX 临时接 PB10 或 PB11 监听 AT 交互，正常依次是 `AT` → `AT+CWJAP` → `WIFI GOT IP` → `CONNECT` → `>`。
5. **确认上线**：PC 上 `python mqtt_demo.py --watch`，应看到 `guide/status -> online`，随后每 2 秒一条 `guide/dht11`。
6. **验证下行**：发 `--cmd on`，LED 开始红绿蓝循环；发 `--cmd off`，全灭；`toggle` 翻转。
7. **交叉验证**：按板载 KEY1 或串口发 `1`/`2`，效果应与 MQTT 命令一致（同一队列），可据此区分"命令没到"和"LED 任务坏了"。

---

## 五、典型联动玩法

- **温湿度看板**：`--watch` 常开，或 MQTTX 订阅 `guide/#`，或把 `guide/dht11` 接进 Node-RED / Home Assistant 做曲线与阈值告警。
- **定时开关灯**（Windows 计划任务 / Linux cron）：
  ```bash
  mosquitto_pub -h <broker> -t guide/led -m on
  ```
- **阈值联动**（Python 片段，收到高温自动开灯示警）：
  ```python
  import paho.mqtt.client as mqtt, json
  def on_msg(c, u, m):
      if m.topic == "guide/dht11" and json.loads(m.payload)["temp"] > 30:
          c.publish("guide/led", "on")
  c = mqtt.Client(); c.on_message = on_msg
  c.connect("<broker>", 1883); c.subscribe("guide/#"); c.loop_forever()
  ```
- **断线自检**：设备 90 秒收不到任何下行报文会重连，重连后重新发 `online`；可用 `guide/status` 的重复出现判断链路稳定性。

---

## 六、排障速查

| 现象 | 排查顺序 |
|---|---|
| 本地串口无温湿度 | 与 MQTT 无关，先查 DHT11 接线/上拉电阻、供电、BOOT0 |
| 卡在 `AT` 无响应 | 跳帽 9/10/11/12、波特率（部分模块出厂 9600）、EN/RST 电平 |
| 卡在 `WIFI GOT IP` | 关热点 Wi-Fi 6 开关、确认 2.4GHz / WPA2、SSID 密码、热点允许新设备 |
| 有 `WIFI GOT IP` 但 `CONNECT` 失败 | broker 地址/端口、防火墙 1883、手机是否开移动数据（方式 A）、域名 DNS（换 IP 可绕过） |
| 连上但 PC 收不到 `online` | broker 是否同一台、`guide/#` 订阅是否生效、clientId 是否被别的客户端占用 |
| 命令发出 LED 不动 | 载荷必须恰好是 `on`/`off`/`toggle`；用 KEY1 或串口 `1` 验证 LED 任务本身 |
| 频繁掉线 | ESP8266 3.3V 供电、WiFi 信号、`MQTT_CLIENT_ID` 重复 |

---

## 七、扩展：把蜂鸣器（或更多设备）纳入 MQTT（当前未实施）

现有代码只把下行命令接到 `qLed`。若要远程控制蜂鸣器，改四处即可，工程分组与包含路径无需动：

1. `main.c`：`#define ENABLE_BEEP 1`（当前为 0），启用 `qBeep` 与 `Task_BEEP`。
2. `app_mqtt.h/.c`：仿照 `MQTT_SetLedQueue()` 增加 `MQTT_SetBeepQueue()`，在 `main()` 里注册 `qBeep`。
3. `mqtt_config.h`：加 `MQTT_TOPIC_BEEP "guide/beep"` 和命令宏（如 `"on"`/`"off"`）。
4. `app_mqtt.c` 的 `MQTT_HandlePacket()`：在 `MQTT_PUBLISH` 分支增加对 `guide/beep` 的判断，映射到 `CMD_BEEP_ON/OFF/TOGGLE` 后 `xQueueSend(s_qBeep, ...)`；`MQTT_BuildSubscribe` 的订阅数从 1 改成 2。

改完重新编译烧录，即可用 `mosquitto_pub -t guide/beep -m on` 远程鸣叫。同样思路可继续加"查询状态""改上报周期"等主题。

---

**当前状态**：固件编译 0 Error / 0 Warning（Code=20588 / RO=5600 / RW=284 / ZI=22236），HEX 74510 字节，**尚未烧录**；本机无 ST-LINK，仅 COM3/CH340。配置已填热点 `iQOO Neo9` / `12345678`。

---

## 九、手机控制面板（零部署，推荐）

`Demo_Code/mqtt_panel.html` 是一个**单文件手机操控软件**：MQTT 客户端库已内联，
无需安装 App、无需 PC 开服务、无需外网 CDN。用微信/QQ 把这个 HTML 发到手机，
用手机浏览器打开（或浏览器菜单「添加到主屏幕」当 App 用）即可。

- 默认地址 `ws://broker.emqx.io:8083/mqtt`（MQTT over WebSocket，与设备 TCP 1883
  连的是同一个公共 broker，消息互通）；页面以 https 打开时自动切 `wss://...:8084/mqtt`。
- 自动订阅 `guide/#`：温湿度卡片实时刷新、显示设备上线状态与 LED 状态、滚动消息日志。
- 三个大按钮直接向 `guide/led` 发 `on` / `off` / `toggle`，载荷与固件精确匹配要求一致。
- 客户端 ID 随机生成，不会和设备的 `stm32f103_guide_01` 冲突；断线自动重连。
- 前提：手机热点 `iQOO Neo9` 开着 **2.4GHz + 关 Wi‑Fi 6 开关 + 移动数据**，
  让 ESP8266 能上公网；固件 `MQTT_BROKER_HOST` 保持 `broker.emqx.io`。

已实测：WebSocket 握手、MQTT 3.1.1 CONNECT（CONNACK rc=0）、SUBACK、PUBLISH 收发全部通过。
若更想用应用市场里的原生 App，可搜 **IoT MQTT Panel**，填 `broker.emqx.io:1883`、
订阅 `guide/#`、把 Switch 控件绑到 `guide/led`（On=`on`，Off=`off`），效果相同。
