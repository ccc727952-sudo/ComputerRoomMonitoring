#ifndef CONFIG_STORE_H
#define CONFIG_STORE_H

#include "stm32f10x.h"

#define CONFIG_STR_LEN 32   //网络配置字符串最大长度（含结束符）

//ConfigStore_ParseAndSave 的返回值
#define CONFIG_RESULT_CHANGED   0   //配置有变化，已写入EEPROM
#define CONFIG_RESULT_NULL      1   //传入的JSON为空
#define CONFIG_RESULT_JSON_ERR  2   //JSON解析失败
#define CONFIG_RESULT_TYPE_ERR  3   //未知的configtype
#define CONFIG_RESULT_SAME      4   //配置与上次相同，未写入EEPROM

//阈值配置（对应 configtype=1）
typedef struct
{
    u8  state;          //窗帘 空调 告警 显示 四个开关位
    u8  tempMax;        //温度阈值
    u8  humiMax;        //湿度阈值
    u16 smokeMax;       //烟雾阈值
    u16 sunshineMax;    //光照阈值
} ConfigThreshold;

//网络配置（对应 configtype=2）
typedef struct
{
    char backend_server[CONFIG_STR_LEN];
    char mqtt_server[CONFIG_STR_LEN];
    char wifi_username[CONFIG_STR_LEN];
    char wifi_ssid[CONFIG_STR_LEN];
} ConfigNetwork;

//完整配置，整体保存在EEPROM中
typedef struct
{
    u8 valid;                   //1=有效
    ConfigThreshold threshold;  //阈值配置
    ConfigNetwork   network;    //网络配置
} ConfigData;

extern ConfigData g_config;     //全局配置，任务中可直接读取

void ConfigStore_Init(void);                        //初始化EEPROM并加载配置
void ConfigStore_Load(void);                        //从EEPROM读取配置
void ConfigStore_Save(void);                        //把配置写入EEPROM
void ConfigStore_Print(void);                       //打印当前配置（用于开机验证）
u8   ConfigStore_ParseAndSave(const char *json);    //解析JSON并保存，0=成功

#endif
