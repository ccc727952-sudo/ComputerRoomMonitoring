#ifndef ESP32_AT_H
#define ESP32_AT_H

#include "stm32f10x.h"

/* AT 指令执行结果 */
#define ESP32_OK       0    /* 成功：收到 OK 或期望关键字 */
#define ESP32_ERROR   -1    /* 失败：收到 ERROR / FAIL */
#define ESP32_TIMEOUT -2    /* 超时：指定时间内没收到期望回复 */
#define ESP32_BUSY    -3    /* ESP32 忙：收到 busy */

/* MQTT 服务器端口（EEPROM 里的 mqtt_server 只存 IP/域名，端口在此指定） */
#define ESP32_MQTT_PORT   1883

/* 采集数据上报的 MQTT 主题 */
#define ESP32_MQTT_PUB_TOPIC "esp32/data"

/* 初始化 USART2 并等待 ESP32-C3 启动完成 */
void ESP32_Init(u32 baud);

/*
 * 发送一条 AT 指令并等待回复，收发过程会通过 printf 回显到 USART1
 * cmd        : 指令本体，不带 \r\n，如 "AT+CWMODE=1"
 * expect     : 期望出现的关键字；传 NULL 表示收到 "OK" 即成功
 * timeout_ms : 等待超时（毫秒）
 * 返回       : ESP32_OK / ESP32_ERROR / ESP32_TIMEOUT / ESP32_BUSY
 */
int ESP32_AT_SendCmd(const char *cmd, const char *expect, u32 timeout_ms);

/* 按 EEPROM 中的网络配置连接 WiFi 和 MQTT 服务器（需在任务中调用） */
int ESP32_AT_Config(void);

/* 软复位 ESP32-C3 */
void ESP32_AT_Reset(void);

/* 向 MQTT 服务器发布一条消息（payload 中的双引号会自动转义） */
int ESP32_MQTT_Publish(const char *topic, const char *payload);

/* 创建 WiFi 配置任务（在 start_task_fun 中调用，内部完成USART2初始化+AT配置） */
void createWifiTask(void);

#endif