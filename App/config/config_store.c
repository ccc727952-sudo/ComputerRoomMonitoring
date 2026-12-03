#include "config_store.h"
#include "24cxx.h"
#include "jsmn.h"
#include <string.h>
#include <stdio.h>

#define CONFIG_MAGIC0     0x5A//配置文件魔数0
#define CONFIG_MAGIC1     0xA5//配置文件魔数1
#define CONFIG_MAGIC_ADDR 0x0//配置文件魔数地址（占0~1，不能与数据区2~139重叠）
#define CONFIG_DATA_ADDR  2//配置数据地址
#define CONFIG_TOKEN_NUM  32//最大token数量

ConfigData g_config;

static jsmntok_t s_tokens[CONFIG_TOKEN_NUM];

//恢复出厂默认配置
static void ConfigStore_SetDefault(void)
{
    memset(&g_config, 0, sizeof(g_config));
    g_config.valid = 1;

    g_config.threshold.state       = 15;
    g_config.threshold.tempMax     = 80;
    g_config.threshold.humiMax     = 80;
    g_config.threshold.smokeMax    = 80;
    g_config.threshold.sunshineMax = 80;

    strcpy(g_config.network.backend_server, "192.168.1.100");
    strcpy(g_config.network.mqtt_server,    "192.168.1.100");
    strcpy(g_config.network.wifi_username,  "");
    strcpy(g_config.network.wifi_ssid,      "CMCC");
}

//在解析结果中查找键对应的值token
static jsmntok_t *Config_FindValue(const char *js, int tokcount, const char *key)
{
    int i;
    int klen = (int)strlen(key);

    for (i = 0; i < tokcount; i++)
    {
        if (s_tokens[i].type == JSMN_STRING &&
            (s_tokens[i].end - s_tokens[i].start) == klen &&
            strncmp(js + s_tokens[i].start, key, klen) == 0)
        {
            if (i + 1 < tokcount)
            {
                return &s_tokens[i + 1];
            }
        }
    }
    return NULL;
}

//取无符号整数值
static u32 Config_GetUint(const char *js, int tokcount, const char *key, u32 def)
{
    jsmntok_t *tok = Config_FindValue(js, tokcount, key);
    u32 value = 0;
    int i;

    if (tok == NULL) return def;

    for (i = tok->start; i < tok->end; i++)
    {
        if (js[i] >= '0' && js[i] <= '9')
        {
            value = value * 10 + (u32)(js[i] - '0');
        }
    }
    return value;
}

//取字符串值
static void Config_GetStr(const char *js, int tokcount, const char *key, char *out, u16 outlen)
{
    jsmntok_t *tok = Config_FindValue(js, tokcount, key);
    int len;

    if (tok == NULL || tok->type != JSMN_STRING || outlen == 0) return;

    len = tok->end - tok->start;
    if (len > (int)outlen - 1) len = (int)outlen - 1;

    memcpy(out, js + tok->start, len);
    out[len] = '\0';
}

void ConfigStore_Init(void)
{
    AT24CXX_Init();
    ConfigStore_Load();
}

void ConfigStore_Load(void)
{
    u8 magic[2];

    AT24CXX_Read(CONFIG_MAGIC_ADDR, magic, 2);
    if (magic[0] != CONFIG_MAGIC0 || magic[1] != CONFIG_MAGIC1)
    {
        //第一次上电或EEPROM被擦除，写入默认配置
        ConfigStore_SetDefault();
        ConfigStore_Save();
        return;
    }

    AT24CXX_Read(CONFIG_DATA_ADDR, (u8 *)&g_config, (u16)sizeof(g_config));
    if (g_config.valid != 1)
    {
        ConfigStore_SetDefault();
        ConfigStore_Save();
    }
}

void ConfigStore_Save(void)
{
    u8 magic[2];

    magic[0] = CONFIG_MAGIC0;
    magic[1] = CONFIG_MAGIC1;
    g_config.valid = 1;

    AT24CXX_Write(CONFIG_MAGIC_ADDR, magic, 2);
    AT24CXX_Write(CONFIG_DATA_ADDR, (u8 *)&g_config, (u16)sizeof(g_config));
}

//打印当前配置
void ConfigStore_Print(void)
{
    printf("===== EEPROM config =====\r\n");
    printf("valid       : %d\r\n", g_config.valid);
    printf("state       : %d\r\n", g_config.threshold.state);
    printf("temperature : %d\r\n", g_config.threshold.tempMax);
    printf("humidity    : %d\r\n", g_config.threshold.humiMax);
    printf("light       : %d\r\n", g_config.threshold.sunshineMax);
    printf("smoke       : %d\r\n", g_config.threshold.smokeMax);
    printf("backend     : %s\r\n", g_config.network.backend_server);
    printf("mqtt        : %s\r\n", g_config.network.mqtt_server);
    printf("wifi_user   : %s\r\n", g_config.network.wifi_username);
    printf("wifi_ssid   : %s\r\n", g_config.network.wifi_ssid);
    printf("=========================\r\n");
}

u8 ConfigStore_ParseAndSave(const char *json)
{
    jsmn_parser parser;
    int tokcount;
    int type;

    if (json == NULL) return 1;

    jsmn_init(&parser);
    tokcount = jsmn_parse(&parser, json, strlen(json), s_tokens, CONFIG_TOKEN_NUM);
    if (tokcount < 0) return 2;

    type = (int)Config_GetUint(json, tokcount, "configtype", 0);

    if (type == 1)          //阈值配置
    {
        g_config.threshold.state       = (u8)Config_GetUint(json, tokcount, "state",       g_config.threshold.state);
        g_config.threshold.tempMax     = (u8)Config_GetUint(json, tokcount, "temperature", g_config.threshold.tempMax);
        g_config.threshold.humiMax     = (u8)Config_GetUint(json, tokcount, "humidity",    g_config.threshold.humiMax);
        g_config.threshold.sunshineMax = (u16)Config_GetUint(json, tokcount, "light",      g_config.threshold.sunshineMax);
        g_config.threshold.smokeMax    = (u16)Config_GetUint(json, tokcount, "smoke",      g_config.threshold.smokeMax);
    }
    else if (type == 2)     //网络配置
    {
        Config_GetStr(json, tokcount, "backend_server", g_config.network.backend_server, CONFIG_STR_LEN);
        Config_GetStr(json, tokcount, "mqtt_server",    g_config.network.mqtt_server,    CONFIG_STR_LEN);
        Config_GetStr(json, tokcount, "wifi_username",  g_config.network.wifi_username,  CONFIG_STR_LEN);
        Config_GetStr(json, tokcount, "wifi_ssid",      g_config.network.wifi_ssid,      CONFIG_STR_LEN);
    }
    else
    {
        return 3;           //未知的configtype
    }

    ConfigStore_Save();
    return 0;
}
