#include "mqtt_packet.h"
#include <string.h>

/* MQTT 剩余长度：变长整数，每字节低 7 位为数据，最高位表示还有后续字节 */
static uint16_t MQTT_EncodeRemLen(uint8_t *out, uint32_t len)
{
    uint16_t n = 0;
    uint8_t d;

    do
    {
        d = (uint8_t)(len % 128);
        len /= 128;
        if (len) d |= 0x80;
        out[n++] = d;
    } while (len);

    return n;
}

static void MQTT_PutU16(uint8_t *out, uint16_t v)
{
    out[0] = (uint8_t)(v >> 8);
    out[1] = (uint8_t)(v & 0xFF);
}

uint16_t MQTT_BuildConnect(uint8_t *buf, const char *clientId, uint16_t keepalive)
{
    uint16_t cidLen = (uint16_t)strlen(clientId);
    uint32_t remLen = 10u + 2u + cidLen;
    uint16_t n = 0;

    buf[n++] = 0x10;                 /* CONNECT */
    n += MQTT_EncodeRemLen(&buf[n], remLen);

    MQTT_PutU16(&buf[n], 4); n += 2;
    memcpy(&buf[n], "MQTT", 4); n += 4;
    buf[n++] = 0x04;                 /* 协议级别 3.1.1 */
    buf[n++] = 0x02;                 /* 清理会话，无遗嘱/用户名/密码 */
    MQTT_PutU16(&buf[n], keepalive); n += 2;
    MQTT_PutU16(&buf[n], cidLen); n += 2;
    memcpy(&buf[n], clientId, cidLen); n += cidLen;

    return n;
}

uint16_t MQTT_BuildPublish(uint8_t *buf, const char *topic,
                           const uint8_t *payload, uint16_t len)
{
    uint16_t topicLen = (uint16_t)strlen(topic);
    uint32_t remLen = 2u + topicLen + len;
    uint16_t n = 0;

    buf[n++] = 0x30;                 /* PUBLISH, QoS0, 不保留 */
    n += MQTT_EncodeRemLen(&buf[n], remLen);
    MQTT_PutU16(&buf[n], topicLen); n += 2;
    memcpy(&buf[n], topic, topicLen); n += topicLen;
    if (len)
    {
        memcpy(&buf[n], payload, len);
        n += len;
    }
    return n;
}

uint16_t MQTT_BuildSubscribe(uint8_t *buf, uint16_t packetId, const char *topic)
{
    uint16_t topicLen = (uint16_t)strlen(topic);
    uint32_t remLen = 2u + 2u + topicLen + 1u;
    uint16_t n = 0;

    buf[n++] = 0x82;                 /* SUBSCRIBE，固定头必须含 0x02 */
    n += MQTT_EncodeRemLen(&buf[n], remLen);
    MQTT_PutU16(&buf[n], packetId); n += 2;
    MQTT_PutU16(&buf[n], topicLen); n += 2;
    memcpy(&buf[n], topic, topicLen); n += topicLen;
    buf[n++] = 0x00;                 /* 请求 QoS0 */
    return n;
}

uint16_t MQTT_BuildPingReq(uint8_t *buf)
{
    buf[0] = 0xC0;
    buf[1] = 0x00;
    return 2;
}

void MQTT_ParserInit(MQTT_Parser *p)
{
    p->state  = 0;
    p->header = 0;
    p->remLen = 0;
    p->remMul = 1;
    p->payGot = 0;
}

/* 逐字节喂入 TCP 字节流；返回 1 时 p->header / p->payload 里是一个完整报文 */
uint8_t MQTT_ParseByte(MQTT_Parser *p, uint8_t b)
{
    switch (p->state)
    {
        case 0:
            p->header = b;
            p->remLen = 0;
            p->remMul = 1;
            p->payGot = 0;
            p->state = 1;
            break;

        case 1:
            p->remLen += (uint32_t)(b & 0x7F) * p->remMul;
            if (b & 0x80)
            {
                p->remMul *= 128;
                if (p->remMul > 128u * 128u * 128u)
                {
                    MQTT_ParserInit(p);      /* 非法长度，重新同步 */
                }
                break;
            }
            if (p->remLen == 0)
            {
                p->state = 0;
                return 1;                    /* PINGRESP 等无载荷报文 */
            }
            if (p->remLen > MQTT_PAYLOAD_MAX)
            {
                MQTT_ParserInit(p);          /* 超出缓冲，丢弃该报文 */
                break;
            }
            p->state = 2;
            break;

        case 2:
            p->payload[p->payGot++] = b;
            if (p->payGot >= p->remLen)
            {
                p->state = 0;
                return 1;
            }
            break;

        default:
            MQTT_ParserInit(p);
            break;
    }
    return 0;
}

uint8_t MQTT_GetPublish(const MQTT_Parser *p, char *topic, uint16_t topicMax,
                        const uint8_t **payload, uint16_t *payloadLen)
{
    uint16_t topicLen;
    uint16_t i;

    if (p->remLen < 2) return 0;
    topicLen = (uint16_t)((p->payload[0] << 8) | p->payload[1]);
    if ((uint32_t)topicLen + 2u > p->remLen) return 0;
    if (topicLen >= topicMax) return 0;

    for (i = 0; i < topicLen; i++)
    {
        topic[i] = (char)p->payload[2 + i];
    }
    topic[topicLen] = 0;

    *payload    = &p->payload[2 + topicLen];
    *payloadLen = (uint16_t)(p->remLen - 2u - topicLen);
    return 1;
}
