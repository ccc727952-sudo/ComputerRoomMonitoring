#include "esp32_at.h"
#include "usart2.h"
#include "config_store.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdio.h>

#define WIFI_TASK_NAME        "wifi_task"
#define WIFI_TASK_STACK_DEPTH 256
#define WIFI_TASK_PRIORITY    4


#define ESP32_ECHO      1                 /* 1=把收发过程回显到 USART1（printf） */
#define ESP32_LINE_LEN  128               /* 单行最大长度 */
#define ESP32_POLL_MS   10                /* 轮询接收标志的间隔 */

static char s_line[ESP32_LINE_LEN];

/* 清空 USART2 接收缓冲区（发送指令前调用，丢弃残留数据） */
static void ESP32_FlushRx(void)
{
    USART2_FlushRx();
}

/*
 * 从环形缓冲区逐字节拼出一行（以 '\n' 结尾）
 * 返回 1：读到一行；返回 0：超时
 */
static u8 ESP32_ReadLine(char *out, u16 maxlen, u32 timeout_ms)
{
    TickType_t start = xTaskGetTickCount();
    u16 idx = 0;
    u8  data;

    out[0] = '\0';

    while((xTaskGetTickCount() - start) < pdMS_TO_TICKS(timeout_ms))
    {
        if(USART2_ReadByte(&data))
        {
            if(data == '\n')
            {
                if(idx > 0 && out[idx - 1] == '\r') idx--; //去掉行尾 \r
                out[idx] = '\0';
                return 1;
            }
            if(idx < maxlen - 1) out[idx++] = (char)data;
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(ESP32_POLL_MS));
        }
    }
    return 0;
}

void ESP32_Init(u32 baud)
{
    USART2_Init(baud);
    vTaskDelay(pdMS_TO_TICKS(500));   /* 等待 ESP32-C3 上电启动 */
}

int ESP32_AT_SendCmd(const char *cmd, const char *expect, u32 timeout_ms)
{
    TickType_t start;

    if(cmd == NULL) return ESP32_ERROR;

    ESP32_FlushRx();   /* 丢掉上一次的残留回复 */

#if ESP32_ECHO
    printf("[AT ] %s\r\n", cmd);
#endif

    USART2_SendString(cmd);
    USART2_SendString("\r\n");

    start = xTaskGetTickCount();
    while((xTaskGetTickCount() - start) < pdMS_TO_TICKS(timeout_ms))
    {
        if(!ESP32_ReadLine(s_line, ESP32_LINE_LEN, 50)) continue;

#if ESP32_ECHO
        if(s_line[0] != '\0') printf("[C3 ] %s\r\n", s_line);
#endif

        if(strstr(s_line, "ERROR") != NULL || strstr(s_line, "FAIL") != NULL)
            return ESP32_ERROR;

        if(strstr(s_line, "busy") != NULL)
            return ESP32_BUSY;

        if(expect != NULL)
        {
            if(strstr(s_line, expect) != NULL) return ESP32_OK;
        }
        else
        {
            if(strstr(s_line, "OK") != NULL) return ESP32_OK;
        }
    }

    return ESP32_TIMEOUT;
}

int ESP32_AT_Config(void)
{
    char cmd[96];
    int ret;

    printf("===== ESP32-C3 AT config =====\r\n");

    /* 1. 测试通信 */
    ret = ESP32_AT_SendCmd("AT", NULL, 2000);
    if(ret != ESP32_OK)
    {
        printf("esp32 no response(%d)\r\n", ret);
        return ret;
    }

    /* 2. 关闭回显，避免回复里带指令本体干扰解析 */
    ESP32_AT_SendCmd("ATE0", NULL, 1000);

    /* 3. WiFi 模式：1 = Station */
    ret = ESP32_AT_SendCmd("AT+CWMODE=1", NULL, 2000);
    if(ret != ESP32_OK) return ret;

    /* 4. 连接路由器（SSID / 密码来自 EEPROM 配置） */
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"",
            g_config.network.wifi_ssid, g_config.network.wifi_username);
    ret = ESP32_AT_SendCmd(cmd, NULL, 20000);
    if(ret != ESP32_OK)
    {
        printf("wifi connect fail(%d)\r\n", ret);
        return ret;
    }
    printf("wifi connected: %s\r\n", g_config.network.wifi_ssid);

    /* 5. 配置 MQTT 客户端参数：LinkID=0，scheme=1（MQTT over TCP）
     *    client_id 固定，用户名/密码留空；若服务器要求认证，在这里填入 */
    sprintf(cmd, "AT+MQTTUSERCFG=0,1,\"esp-c3\",\"rong\",\"123456\",0,0,\"\"");
    ret = ESP32_AT_SendCmd(cmd, NULL, 2000);
    if(ret != ESP32_OK)
    {
        printf("mqtt usercfg fail(%d)\r\n", ret);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);
        return ret;
    }

    /* 6. 连接 MQTT 服务器（IP/域名来自 EEPROM，端口用宏） */
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%d,1",
            g_config.network.mqtt_server, ESP32_MQTT_PORT);
    ret = ESP32_AT_SendCmd(cmd, NULL, 10000);
    if(ret != ESP32_OK)
    {
        printf("mqtt connect fail(%d)\r\n", ret);
        return ret;
    }
    printf("mqtt connected: %s:%d\r\n", g_config.network.mqtt_server, ESP32_MQTT_PORT);

    return ESP32_OK;
}

void ESP32_AT_Reset(void)
{
    ESP32_AT_SendCmd("AT+RST", NULL, 1000);
    vTaskDelay(pdMS_TO_TICKS(1500));   /* 等待重启完成 */
}

/* ---------------- WiFi 配置任务 ---------------- */



/* WiFi配置任务：初始化USART2，然后下发AT指令连接WiFi和TCP服务器 */
static void start_wifi_fun(void *params)
{
    vTaskDelay(pdMS_TO_TICKS(1000));   /* 等系统稳定 */
    ESP32_Init(115200);                /* 初始化USART2（内含500ms等待ESP32启动） */
    ESP32_AT_Config();                 /* 连WiFi+TCP，收发过程回显到USART1 */

    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void createWifiTask(void)
{
    BaseType_t x_result = xTaskCreate((TaskFunction_t)start_wifi_fun,
                                      WIFI_TASK_NAME,
                                      (configSTACK_DEPTH_TYPE)WIFI_TASK_STACK_DEPTH,
                                      NULL,
                                      (UBaseType_t)WIFI_TASK_PRIORITY,
                                      NULL);
    if(x_result == pdPASS) printf("create wifi task success!\r\n");
}