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

/*******************************************************************************
* 函 数 名         : ConfigStore_SetDefault
* 函数功能		   : 恢复出厂默认配置（阈值全 80，state=15）
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : Config_FindValue
* 函数功能		   : 在jsmn解析结果中查找指定键，返回其值token
* 输    入         : js:JSON字符串 tokcount:token数量 key:键名
* 输    出         : 值token指针，未找到返回NULL
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : Config_GetUint
* 函数功能		   : 从JSON中取出指定键的无符号整数值
* 输    入         : js:JSON字符串 tokcount:token数量 key:键名 def:键不存在时的默认值
* 输    出         : 取到的整数值
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : Config_GetStr
* 函数功能		   : 从JSON中取出指定键的字符串（超长自动截断并补结束符）
* 输    入         : js:JSON字符串 tokcount:token数量 key:键名 out:输出缓冲区 outlen:缓冲区大小
* 输    出         : 无
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : ConfigStore_Init
* 函数功能		   : 初始化EEPROM并加载配置（首次上电写入默认值）
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
void ConfigStore_Init(void)
{
    AT24CXX_Init();
    ConfigStore_Load();
}

/*******************************************************************************
* 函 数 名         : ConfigStore_Load
* 函数功能		   : 从EEPROM读取配置，魔数不对或无效时恢复默认值
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : ConfigStore_Save
* 函数功能		   : 把当前配置和魔数写入EEPROM
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
void ConfigStore_Save(void)
{
    u8 magic[2];

    magic[0] = CONFIG_MAGIC0;
    magic[1] = CONFIG_MAGIC1;
    g_config.valid = 1;

    AT24CXX_Write(CONFIG_MAGIC_ADDR, magic, 2);
    AT24CXX_Write(CONFIG_DATA_ADDR, (u8 *)&g_config, (u16)sizeof(g_config));
}

/*******************************************************************************
* 函 数 名         : ConfigStore_Print
* 函数功能		   : 打印当前内存中的配置（用于开机验证）
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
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

/*******************************************************************************
* 函 数 名         : ConfigStore_ParseAndSave
* 函数功能		   : 解析JSON配置，与当前配置比较，有变化才写入EEPROM
* 输    入         : json:上位机下发的JSON字符串
* 输    出         : 0=有变化已保存 1=空 2=JSON错误 3=类型错误 4=无变化
*******************************************************************************/
u8 ConfigStore_ParseAndSave(const char *json)
{
    jsmn_parser parser;
    int tokcount;
    int type;
    ConfigData newcfg;

    if (json == NULL) return CONFIG_RESULT_NULL;

    jsmn_init(&parser);
    tokcount = jsmn_parse(&parser, json, strlen(json), s_tokens, CONFIG_TOKEN_NUM);
    if (tokcount < 0) return CONFIG_RESULT_JSON_ERR;

    //先拷贝到临时配置，JSON中未指定的字段保持原值
    memcpy(&newcfg, &g_config, sizeof(ConfigData));
    newcfg.valid = 1;

    type = (int)Config_GetUint(json, tokcount, "configtype", 0);

    if (type == 1)          //阈值配置
    {
        newcfg.threshold.state       = (u8)Config_GetUint(json, tokcount, "state",       newcfg.threshold.state);
        newcfg.threshold.tempMax     = (u8)Config_GetUint(json, tokcount, "temperature", newcfg.threshold.tempMax);
        newcfg.threshold.humiMax     = (u8)Config_GetUint(json, tokcount, "humidity",    newcfg.threshold.humiMax);
        newcfg.threshold.sunshineMax = (u16)Config_GetUint(json, tokcount, "light",      newcfg.threshold.sunshineMax);
        newcfg.threshold.smokeMax    = (u16)Config_GetUint(json, tokcount, "smoke",      newcfg.threshold.smokeMax);
    }
    else if (type == 2)     //网络配置
    {
        Config_GetStr(json, tokcount, "backend_server", newcfg.network.backend_server, CONFIG_STR_LEN);
        Config_GetStr(json, tokcount, "mqtt_server",    newcfg.network.mqtt_server,    CONFIG_STR_LEN);
        Config_GetStr(json, tokcount, "wifi_username",  newcfg.network.wifi_username,  CONFIG_STR_LEN);
        Config_GetStr(json, tokcount, "wifi_ssid",      newcfg.network.wifi_ssid,      CONFIG_STR_LEN);
    }
    else
    {
        return CONFIG_RESULT_TYPE_ERR;   //未知的configtype
    }

    //与当前配置比较，完全相同则不重复写EEPROM
    if (memcmp(&newcfg, &g_config, sizeof(ConfigData)) == 0)
    {
        return CONFIG_RESULT_SAME;
    }

    //配置有变化：更新内存并写入EEPROM
    memcpy(&g_config, &newcfg, sizeof(ConfigData));
    ConfigStore_Save();
    return CONFIG_RESULT_CHANGED;
}
