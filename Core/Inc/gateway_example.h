#pragma once

/* Copy to gateway_local.h before editing. Use a different client ID on each board. */
#define MQTT_BROKER_HOST "192.168.10.10"
#define MQTT_BROKER_PORT 1883
#define MQTT_CLIENT_ID   "stm32f407-demo-01"
#define MQTT_TOPIC_PUB   "demo/stm32f407/sensor"
#define PUBLISH_PERIOD_MS 2000

/* Static IPv4 for the board. The gateway is also used for DNS. */
#define IP_ADDR0 192
#define IP_ADDR1 168
#define IP_ADDR2 10
#define IP_ADDR3 20
#define NETMASK_ADDR0 255
#define NETMASK_ADDR1 255
#define NETMASK_ADDR2 255
#define NETMASK_ADDR3 0
#define GW_ADDR0 192
#define GW_ADDR1 168
#define GW_ADDR2 10
#define GW_ADDR3 1
