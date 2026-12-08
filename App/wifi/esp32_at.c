#include "esp32_at.h"
#include "usart2.h"
#include "config_store.h"
#include "GatherDataHandlerMemory.h"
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

extern GatherTargetData targetData;   /* processData() 转换后的数据（定义在 GatherDataHandlerMemory.c） */

/* 清空 USART2 接收缓冲区（发送指令前调用，丢弃残留数据） */
static void ESP32_FlushRx(void)
{
    USART2_FlushRx();
}

/*******************************************************************************
* 函 数 名         : ESP32_ReadLine
* 函数功能		   : 从接收环形缓冲区拼出一行数据（以换行符结尾）
* 输    入         : out:输出缓冲区 maxlen:最大长度 timeout_ms:超时时间(ms)
* 输    出         : 1=读到一行 0=超时
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : ESP32_AT_Config
* 函数功能		   : 按EEPROM中的网络配置连接WiFi和MQTT服务器
* 输    入         : 无
* 输    出         : ESP32_OK=连接成功，其他=失败码
*******************************************************************************/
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

    /* 2. 关闭回显 */
    ESP32_AT_SendCmd("ATE0", NULL, 1000);

    /* 3. WiFi 模式：1 = Station */
    ret = ESP32_AT_SendCmd("AT+CWMODE=1", NULL, 2000);
    if(ret != ESP32_OK) return ret;

    /* 4. 连接路由器 */
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"",
            g_config.network.wifi_ssid, g_config.network.wifi_username);
    ret = ESP32_AT_SendCmd(cmd, NULL, 20000);
    if(ret != ESP32_OK)
    {
        printf("wifi connect fail(%d)\r\n", ret);
        return ret;
    }
    printf("wifi connected: %s\r\n", g_config.network.wifi_ssid);

    /* 5. 先清理 link 0（之前连过/有残留配置时，MQTTUSERCFG 会返回 ERROR） */
    ESP32_AT_SendCmd("AT+MQTTCLEAN=0", NULL, 2000);

    /* 6. 配置 MQTT 客户端参数：LinkID=0，scheme=1（MQTT over TCP） */
    ret = ESP32_AT_SendCmd("AT+MQTTUSERCFG=0,1,\"esp-c3\",\"rong\",\"123456\",0,0,\"\"", NULL, 2000);
    if(ret != ESP32_OK)
    {
        printf("mqtt usercfg fail(%d)\r\n", ret);
        return ret;
    }

    /* 7. 连接 MQTT 服务器：等到 +MQTTCONNECTED 才算真正连上 */
    sprintf(cmd, "AT+MQTTCONN=0,\"%s\",%d,1",
            g_config.network.mqtt_server, ESP32_MQTT_PORT);
    ret = ESP32_AT_SendCmd(cmd, "MQTTCONNECTED", 10000);
    if(ret != ESP32_OK)
    {
        printf("mqtt connect fail(%d)\r\n", ret);
        return ret;
    }
    printf("mqtt connected: %s:%d\r\n", g_config.network.mqtt_server, ESP32_MQTT_PORT);

    return ESP32_OK;
}

/*******************************************************************************
* 函 数 名         : ESP32_AT_Reset
* 函数功能		   : 软复位ESP32-C3并等待重启完成
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
void ESP32_AT_Reset(void)
{
    ESP32_AT_SendCmd("AT+RST", NULL, 1000);
    vTaskDelay(pdMS_TO_TICKS(1500));   /* 等待重启完成 */
}

/*******************************************************************************
* 函 数 名         : ESP32_WaitChar
* 函数功能		   : 等待接收缓冲区中出现指定字符
* 输    入         : ch:目标字符 timeout_ms:超时时间(ms)
* 输    出         : 1=等到 0=超时
*******************************************************************************/
static u8 ESP32_WaitChar(char ch, u32 timeout_ms)
{
    TickType_t start = xTaskGetTickCount();
    u8 data;

    while((xTaskGetTickCount() - start) < pdMS_TO_TICKS(timeout_ms))
    {
        if(USART2_ReadByte(&data))
        {
            if((char)data == ch) return 1;
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(ESP32_POLL_MS));
        }
    }
    return 0;
}

/*******************************************************************************
* 函 数 名         : ESP32_MQTT_Publish
* 函数功能		   : 用MQTTPUBRAW向MQTT服务器发布数据（原样发送不转义）
* 输    入         : topic:主题 payload:数据内容(JSON字符串)
* 输    出         : ESP32_OK=发布成功，其他=失败码
*******************************************************************************/
int ESP32_MQTT_Publish(const char *topic, const char *payload)
{
    char cmd[64];
    u16 len;
    TickType_t start;

    if(topic == NULL || payload == NULL) return ESP32_ERROR;

    len = (u16)strlen(payload);

    /* 调试串口（USART1）回显本次上报的 JSON */
    printf("[JSON] %s%c%c", payload, 13, 10);

    /* 1. 告诉 ESP32 本次要发多少字节 */
    ESP32_FlushRx();
    sprintf(cmd, "AT+MQTTPUBRAW=0,\"%s\",%d,0,0", topic, len);

#if ESP32_ECHO
    printf("[AT ] %s%c%c", cmd, 13, 10);
#endif

    USART2_SendString(cmd);
    USART2_SendString("\r\n");

    /* 2. 等 '>' 提示符 */
    if(!ESP32_WaitChar('>', 3000))
    {
        printf("mqtt pub: no prompt\r\n");
        return ESP32_TIMEOUT;
    }

    /* 3. 原样发送 JSON 数据 */
    USART2_SendData((const u8 *)payload, len);

    /* 4. 等 OK */
    start = xTaskGetTickCount();
    while((xTaskGetTickCount() - start) < pdMS_TO_TICKS(3000))
    {
        if(!ESP32_ReadLine(s_line, ESP32_LINE_LEN, 200)) continue;

#if ESP32_ECHO
        if(s_line[0] != '\0') printf("[C3 ] %s\r\n", s_line);
#endif

        if(strstr(s_line, "OK") != NULL)    return ESP32_OK;
        if(strstr(s_line, "ERROR") != NULL) return ESP32_ERROR;
    }

    return ESP32_TIMEOUT;
}

/* ---------------- WiFi 配置任务 ---------------- */



/*******************************************************************************
* 函 数 名         : start_wifi_fun
* 函数功能		   : WiFi任务：初始化USART2->连WiFi/MQTT->周期上报采集数据
* 输    入         : params:任务参数（未使用）
* 输    出         : 无
*******************************************************************************/
static void start_wifi_fun(void *params)
{
    char json[128];

    vTaskDelay(pdMS_TO_TICKS(1000));   /* 等系统稳定 */
    ESP32_Init(115200);                /* 初始化USART2（内含500ms等待ESP32启动） */

    /* 连接失败（WiFi/MQTT busy、超时等）每 5 秒重试，直到成功 */
    while(ESP32_AT_Config() != ESP32_OK)
    {
        printf("esp32 config retry...\r\n");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }

    while(1)
    {
        /* targetData 是 processData() 转换后的数据：
         * smoke/sunshine 已换算成 0~100，raidrop 1=无水 0=有水 */
        sprintf(json, "{\"temp\":%d,\"humi\":%d,\"smoke\":%d,\"sunshine\":%d,\"raidrop\":%d}",
                targetData.temp, targetData.humi, targetData.smoke,
                targetData.sunshine, targetData.raidrop);

        /* 通过USART2下发给ESP32，由ESP32发布到MQTT */
        ESP32_MQTT_Publish(ESP32_MQTT_PUB_TOPIC, json);

        vTaskDelay(pdMS_TO_TICKS(2000));   /* 每2秒上报一次 */
    }
}

/*******************************************************************************
* 函 数 名         : createWifiTask
* 函数功能		   : 创建WiFi配置任务
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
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