#ifndef __MQTT_CONFIG_H
#define __MQTT_CONFIG_H

/* ============================================================
 * 物联网节点配置：按实际环境修改下面几项即可
 * ============================================================ */

/* 手机热点（iQOO Neo9）：2.4GHz / WPA2 PSK / 密码 12345678
 * 建议关闭热点的"支持 Wi-Fi 6 技术标准"，ESP8266 只支持 802.11 b/g/n */
#define WIFI_SSID             "iQOO Neo9"
#define WIFI_PASSWORD         "12345678"

/* MQTT 服务器：公共测试 broker 需手机热点能上网；
 * 若用电脑跑 Mosquitto，电脑也要连上此热点，再填电脑在该热点的 IP */
#define MQTT_BROKER_HOST      "broker.emqx.io"
#define MQTT_BROKER_PORT      1883

/* 客户端标识：同一 broker 下不能重复 */
#define MQTT_CLIENT_ID        "stm32f103_guide_01"
#define MQTT_KEEPALIVE_S      60

/* 主题 */
#define MQTT_TOPIC_SENSOR     "guide/dht11"
#define MQTT_TOPIC_STATUS     "guide/status"
#define MQTT_TOPIC_LED        "guide/led"

/* 下行命令的有效载荷 */
#define MQTT_CMD_LED_ON       "on"
#define MQTT_CMD_LED_OFF      "off"
#define MQTT_CMD_LED_TOGGLE   "toggle"

/* ESP8266 串口：USART3，PB10=TX，PB11=RX，与板载跳帽一致 */
#define ESP8266_BAUDRATE      115200
#define ESP8266_RX_BUF_SIZE   512

/* 连接与重连参数（毫秒） */
#define MQTT_RETRY_MS         3000
#define MQTT_LINK_TIMEOUT_MS  90000

#endif /* __MQTT_CONFIG_H */
