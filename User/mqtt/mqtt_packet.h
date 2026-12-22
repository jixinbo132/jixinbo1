#ifndef __MQTT_PACKET_H
#define __MQTT_PACKET_H

#include "stm32f10x.h"

/* MQTT 3.1.1 固定报文类型 */
#define MQTT_CONNACK      0x20
#define MQTT_PUBLISH      0x30
#define MQTT_SUBACK       0x90
#define MQTT_PINGRESP     0xD0

#define MQTT_PAYLOAD_MAX  256

typedef struct {
    uint8_t  state;        /* 0=固定头 1=剩余长度 2=可变头+载荷 */
    uint8_t  header;
    uint32_t remLen;
    uint32_t remMul;
    uint8_t  payload[MQTT_PAYLOAD_MAX];
    uint32_t payGot;
} MQTT_Parser;

void     MQTT_ParserInit(MQTT_Parser *p);
uint8_t  MQTT_ParseByte(MQTT_Parser *p, uint8_t b);

uint16_t MQTT_BuildConnect(uint8_t *buf, const char *clientId, uint16_t keepalive);
uint16_t MQTT_BuildPublish(uint8_t *buf, const char *topic,
                           const uint8_t *payload, uint16_t len);
uint16_t MQTT_BuildSubscribe(uint8_t *buf, uint16_t packetId, const char *topic);
uint16_t MQTT_BuildPingReq(uint8_t *buf);

/* 从收到的 PUBLISH 报文中拆出主题与载荷，返回 1 表示格式有效 */
uint8_t  MQTT_GetPublish(const MQTT_Parser *p, char *topic, uint16_t topicMax,
                         const uint8_t **payload, uint16_t *payloadLen);

#endif /* __MQTT_PACKET_H */
