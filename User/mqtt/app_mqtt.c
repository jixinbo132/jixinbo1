#include "app_mqtt.h"
#include "task.h"
#include "mqtt_config.h"
#include "mqtt_packet.h"
#include "bsp_esp8266.h"
#include <string.h>

/* 与 main.c 中 qLed 队列使用的命令码保持一致 */
#define QLED_START      1
#define QLED_STOP       2
#define QLED_TOGGLE     3

static QueueHandle_t  s_qLed = 0;
static DHT11_Data     s_sensor;
static volatile uint8_t s_sensorNew   = 0;
static volatile uint8_t s_sensorValid = 0;

static uint8_t  s_link    = 0;
static uint8_t  s_connack = 0;
static uint32_t s_lastRecv = 0;

void MQTT_SetLedQueue(QueueHandle_t q)
{
    s_qLed = q;
}

void MQTT_SetSensor(const DHT11_Data *data, uint8_t valid)
{
    taskENTER_CRITICAL();
    s_sensor      = *data;
    s_sensorValid = valid;
    s_sensorNew   = 1;
    taskEXIT_CRITICAL();
}

static uint8_t MQTT_MatchCmd(const uint8_t *pay, uint16_t len, const char *cmd)
{
    uint16_t n = (uint16_t)strlen(cmd);

    /* 容忍载荷尾部的空格与回车换行 */
    while (len && (pay[len - 1] == ' ' || pay[len - 1] == '\r' || pay[len - 1] == '\n'))
    {
        len--;
    }
    return (len == n && memcmp(pay, cmd, n) == 0) ? 1 : 0;
}

static void MQTT_HandlePacket(MQTT_Parser *p)
{
    const uint8_t *pay;
    uint16_t len;
    char topic[48];
    uint8_t cmd = 0;

    s_lastRecv = (uint32_t)xTaskGetTickCount();

    switch (p->header)
    {
        case MQTT_CONNACK:
            /* 返回码 0 表示连接被接受 */
            if (p->remLen >= 2 && p->payload[1] == 0)
            {
                s_connack = 1;
            }
            break;

        case MQTT_SUBACK:
        case MQTT_PINGRESP:
            break;

        case MQTT_PUBLISH:
            if (MQTT_GetPublish(p, topic, sizeof(topic), &pay, &len) &&
                strcmp(topic, MQTT_TOPIC_LED) == 0)
            {
                if (MQTT_MatchCmd(pay, len, MQTT_CMD_LED_ON))         cmd = QLED_START;
                else if (MQTT_MatchCmd(pay, len, MQTT_CMD_LED_OFF))    cmd = QLED_STOP;
                else if (MQTT_MatchCmd(pay, len, MQTT_CMD_LED_TOGGLE)) cmd = QLED_TOGGLE;
                if (cmd && s_qLed)
                {
                    xQueueSend(s_qLed, &cmd, 0);
                }
            }
            break;

        default:
            break;
    }
}

/* 组 JSON：{"temp":25.3,"humi":52.1}，不用 sprintf 以保持无 stdio 依赖 */
static uint16_t MQTT_AppendStr(char *out, uint16_t n, const char *s)
{
    while (*s)
    {
        out[n++] = *s++;
    }
    return n;
}

static uint16_t MQTT_AppendNum(char *out, uint16_t n, uint16_t v)
{
    char tmp[6];
    uint16_t t = 0;

    if (v == 0)
    {
        tmp[t++] = '0';
    }
    while (v)
    {
        tmp[t++] = (char)('0' + v % 10);
        v /= 10;
    }
    while (t)
    {
        out[n++] = tmp[--t];
    }
    return n;
}

static uint16_t MQTT_BuildSensorJson(char *out, const DHT11_Data *d)
{
    uint16_t n = 0;

    n = MQTT_AppendStr(out, n, "{\"temp\":");
    if (d->temp_neg) out[n++] = '-';
    n = MQTT_AppendNum(out, n, d->temp_int);
    out[n++] = '.';
    n = MQTT_AppendNum(out, n, d->temp_dec);
    n = MQTT_AppendStr(out, n, ",\"humi\":");
    n = MQTT_AppendNum(out, n, d->humi_int);
    out[n++] = '.';
    n = MQTT_AppendNum(out, n, d->humi_dec);
    out[n++] = '}';
    out[n] = 0;
    return n;
}

static void MQTT_DrainBytes(MQTT_Parser *parser)
{
    while (ESP8266_RxAvailable())
    {
        if (MQTT_ParseByte(parser, ESP8266_RxPop()))
        {
            MQTT_HandlePacket(parser);
        }
    }
}

/* 建立 MQTT 会话：CONNECT -> 等 CONNACK -> SUBSCRIBE -> 发布上线 */
static uint8_t MQTT_OpenSession(MQTT_Parser *parser, uint8_t *buf)
{
    uint16_t n;
    uint32_t waited = 0;

    s_connack = 0;
    n = MQTT_BuildConnect(buf, MQTT_CLIENT_ID, MQTT_KEEPALIVE_S);
    ESP8266_SendRaw(buf, n);

    while (!s_connack && waited < 5000)
    {
        MQTT_DrainBytes(parser);
        vTaskDelay(10);
        waited += 10;
    }
    if (!s_connack) return 0;

    n = MQTT_BuildSubscribe(buf, 1, MQTT_TOPIC_LED);
    ESP8266_SendRaw(buf, n);

    n = MQTT_BuildPublish(buf, MQTT_TOPIC_STATUS,
                          (const uint8_t *)"online", 6);
    ESP8266_SendRaw(buf, n);

    s_lastRecv = (uint32_t)xTaskGetTickCount();
    return 1;
}

void MQTT_Task(void *arg)
{
    MQTT_Parser parser;
    uint8_t  buf[MQTT_PAYLOAD_MAX + 32];
    char     json[64];
    DHT11_Data snap;
    uint16_t n;
    uint32_t lastPing = 0;
    uint32_t now;

    (void)arg;
    ESP8266_Init();
    MQTT_ParserInit(&parser);
    vTaskDelay(1000);          /* 等 ESP8266 上电稳定 */

    for (;;)
    {
        if (!s_link)
        {
            if (ESP8266_ConnectWiFi() &&
                ESP8266_ConnectTCP(MQTT_BROKER_HOST, MQTT_BROKER_PORT) &&
                MQTT_OpenSession(&parser, buf))
            {
                s_link = 1;
                lastPing = (uint32_t)xTaskGetTickCount();
            }
            else
            {
                ESP8266_CloseLink();
                vTaskDelay(MQTT_RETRY_MS);
                continue;
            }
        }

        MQTT_DrainBytes(&parser);

        /* 有新温湿度数据就发布一次 */
        if (s_sensorNew)
        {
            taskENTER_CRITICAL();
            snap = s_sensor;
            s_sensorNew = 0;
            taskEXIT_CRITICAL();

            if (s_sensorValid)
            {
                n = MQTT_BuildSensorJson(json, &snap);
                n = MQTT_BuildPublish(buf, MQTT_TOPIC_SENSOR,
                                      (const uint8_t *)json, n);
                ESP8266_SendRaw(buf, n);
            }
        }

        now = (uint32_t)xTaskGetTickCount();

        /* keepalive 的 2/3 处发心跳，留出网络往返余量 */
        if (now - lastPing >= (uint32_t)MQTT_KEEPALIVE_S * 1000u * 2u / 3u)
        {
            n = MQTT_BuildPingReq(buf);
            ESP8266_SendRaw(buf, n);
            lastPing = now;
        }

        /* 长时间无任何下行报文则判定掉线并重连 */
        if (now - s_lastRecv > MQTT_LINK_TIMEOUT_MS)
        {
            s_link = 0;
            ESP8266_CloseLink();
            MQTT_ParserInit(&parser);
            continue;
        }

        vTaskDelay(10);
    }
}
