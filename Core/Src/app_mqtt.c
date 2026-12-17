/* FreeRTOS 采集、发布任务与 lwIP MQTT 回调。 */
#include "gateway_config.h"
#include "app_mqtt.h"
#include "modbus_master.h"

#include "FreeRTOS.h"
#include "task.h"

#include "lwip/tcpip.h"
#include "lwip/dns.h"
#include "lwip/apps/mqtt.h"

#include <stdio.h>
#include <string.h>

/* MQTT 客户端实例 */
static mqtt_client_t *s_mqtt = NULL;
static volatile uint8_t s_connected = 0;

/* DNS 解析结果：回调里填充，主任务等待 */
static ip_addr_t     s_broker_ip;
static volatile uint8_t s_dns_done = 0;

/* 数据共享：采集任务写，MQTT 任务读。当前版本直接共享最新值，未加锁 */
static sensor_data_t s_sensor;
static uint8_t       s_sensor_valid = 0;

/* ============ DNS 解析完成回调 ============ */
static void dns_found_cb(const char *name, const ip_addr_t *ipaddr, void *arg)
{
    (void)arg;
    if (ipaddr != NULL) {
        s_broker_ip = *ipaddr;
        s_dns_done = 1;
        printf("[MQTT] DNS 解析成功: %s -> %s\r\n", name, ipaddr_ntoa(ipaddr));
    } else {
        s_dns_done = 0;
        printf("[MQTT] DNS 解析失败：%s\r\n", name);
    }
}

/* ============ MQTT 事件回调 ============ */
static void mqtt_connection_cb(mqtt_client_t *client, void *arg, mqtt_connection_status_t status)
{
    (void)client; (void)arg;

    if (status == MQTT_CONNECT_ACCEPTED) {
        printf("[MQTT] 已连接 %s\r\n", MQTT_BROKER_HOST);
        s_connected = 1;
    } else {
        printf("[MQTT] 连接失败/断开，状态码=%d\r\n", (int)status);
        s_connected = 0;
    }
}

/* 发布完成回调（本工程只上报不订阅，这里仅打日志）*/
static void mqtt_pub_cb(void *arg, err_t err)
{
    (void)arg;
    if (err != ERR_OK) {
        printf("[MQTT] 发布失败 err=%d\r\n", (int)err);
    }
}

/* 采集结果供发布任务读取。 */
static void Task_SensorCollect(void *param)
{
    (void)param;
    sensor_data_t d;
    int ret;

    for (;;) {
        ret = Sensor_Read(&d);
        if (ret == 0) {
            s_sensor = d;
            s_sensor_valid = 1;
            printf("[SENSOR] 温度 %.1f ℃  湿度 %.1f %%RH\r\n", d.temp, d.humidity);
        } else {
            s_sensor_valid = 0;
            printf("[SENSOR] 读取失败 err=%d\r\n", ret);
        }
        vTaskDelay(pdMS_TO_TICKS(PUBLISH_PERIOD_MS));
    }
}

/* ============ MQTT 上报任务 ============ */
static void Task_MqttPublish(void *param)
{
    (void)param;
    err_t     err;
    char      payload[160];

    struct mqtt_connect_client_info_t ci;
    memset(&ci, 0, sizeof(ci));
    ci.client_id   = MQTT_CLIENT_ID;
    ci.client_user = NULL;
    ci.client_pass = NULL;
    ci.keep_alive  = 60;
    ci.will_topic  = NULL;
    ci.will_msg    = NULL;
    ci.will_qos    = 0;
    ci.will_retain = 0;

    for (;;) {
        /* ---- 1. DNS 解析 broker 域名（异步，结果进回调）---- */
        s_dns_done = 0;
        printf("[MQTT] 正在解析 %s ...\r\n", MQTT_BROKER_HOST);
        err = dns_gethostbyname(MQTT_BROKER_HOST, &s_broker_ip, dns_found_cb, NULL);
        if (err == ERR_OK) {
            /* 同步命中缓存，立即得到结果 */
            s_dns_done = 1;
        }

        /* 等待 DNS 回调填充结果（最多等 10 秒）*/
        uint32_t dns_wait = 0;
        while (!s_dns_done && dns_wait < 100) {
            vTaskDelay(pdMS_TO_TICKS(100));
            dns_wait++;
        }
        if (!s_dns_done) {
            /* DNS 失败后重试同一目标，避免发往其他服务器。 */
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }

        /* ---- 2. 创建客户端并连接 ---- */
        if (s_mqtt == NULL) {
            s_mqtt = mqtt_client_new();
        }
        if (s_mqtt == NULL) {
            printf("[MQTT] mqtt_client_new 失败\r\n");
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }

        s_connected = 0;
        mqtt_client_connect(s_mqtt, &s_broker_ip, MQTT_BROKER_PORT,
                            mqtt_connection_cb, NULL, &ci);

        /* ---- 3. 等连接结果（最多 10 秒）---- */
        uint32_t wait = 0;
        while (!s_connected && wait < 100) {
            vTaskDelay(pdMS_TO_TICKS(100));
            wait++;
        }
        if (!s_connected) {
            printf("[MQTT] 连接超时/被拒，5 秒后重连\r\n");
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }

        /* ---- 4. 连接成功后，循环上报 ---- */
        printf("[MQTT] 开始周期上报（每 %d 秒）\r\n", PUBLISH_PERIOD_MS / 1000);
        while (s_connected) {
            if (s_sensor_valid) {
                snprintf(payload, sizeof(payload),
                         "{\"temp\":%.1f,\"humi\":%.1f}",
                         s_sensor.temp, s_sensor.humidity);

                err = mqtt_publish(s_mqtt, MQTT_TOPIC_PUB, payload,
                                   (u16_t)strlen(payload), 0, 0, mqtt_pub_cb, NULL);
                if (err == ERR_OK) {
                    printf("[MQTT] 发布: %s\r\n", payload);
                }
            } else {
                printf("[MQTT] 传感器数据无效，跳过本次上报\r\n");
            }

            vTaskDelay(pdMS_TO_TICKS(PUBLISH_PERIOD_MS));
        }

        /* 连接断开（s_connected 被回调清零），回到外层重连 */
        printf("[MQTT] 连接断开，重新连接\r\n");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* 在 main 里调用：创建采集 + 上报任务 */
void App_MqttStart(void)
{
    xTaskCreate(Task_SensorCollect, "mqtt_sensor", 512, NULL, 3, NULL);
    xTaskCreate(Task_MqttPublish,  "mqtt_pub",    1024, NULL, 3, NULL);
}
