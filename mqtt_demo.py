# -*- coding: utf-8 -*-
"""STM32 物联网节点调试助手：订阅温湿度、发布 LED 控制命令。

用法:
    pip install paho-mqtt
    python mqtt_demo.py --watch
    python mqtt_demo.py --cmd on
    python mqtt_demo.py --host 192.168.1.10 --watch
"""
import argparse
import json
import time

try:
    import paho.mqtt.client as mqtt
except ImportError:
    raise SystemExit("缺少依赖，请先执行: pip install paho-mqtt")

TOPIC_SENSOR = "guide/dht11"
TOPIC_STATUS = "guide/status"
TOPIC_LED = "guide/led"
VALID_CMDS = ("on", "off", "toggle")


def on_connect(client, userdata, flags, rc, properties=None):
    if rc != 0:
        print("连接失败，返回码:", rc)
        return
    print("已连接 broker，订阅主题: guide/#")
    client.subscribe("guide/#")


def on_message(client, userdata, msg):
    text = msg.payload.decode("utf-8", "replace")
    stamp = time.strftime("%H:%M:%S")
    if msg.topic == TOPIC_SENSOR:
        try:
            data = json.loads(text)
            print("[%s] 温度 %s C, 湿度 %s %%RH" %
                  (stamp, data.get("temp"), data.get("humi")))
        except ValueError:
            print("[%s] %s -> %s (非 JSON)" % (stamp, msg.topic, text))
    else:
        print("[%s] %s -> %s" % (stamp, msg.topic, text))


def main():
    parser = argparse.ArgumentParser(description="STM32 MQTT 节点调试助手")
    parser.add_argument("--host", default="broker.emqx.io", help="MQTT broker 地址")
    parser.add_argument("--port", type=int, default=1883, help="MQTT 端口")
    parser.add_argument("--cmd", choices=VALID_CMDS, help="发送一次 LED 控制命令")
    parser.add_argument("--watch", action="store_true", help="持续订阅温湿度")
    args = parser.parse_args()

    if not args.cmd and not args.watch:
        parser.print_help()
        return

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2 if hasattr(mqtt, "CallbackAPIVersion") else None)
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(args.host, args.port, 60)

    if args.cmd:
        client.loop_start()
        time.sleep(1)
        info = client.publish(TOPIC_LED, args.cmd)
        info.wait_for_publish()
        print("已向 %s 发送: %s" % (TOPIC_LED, args.cmd))
        time.sleep(1)
        client.loop_stop()
    else:
        print("按 Ctrl+C 退出")
        client.loop_forever()

    client.disconnect()


if __name__ == "__main__":
    main()
