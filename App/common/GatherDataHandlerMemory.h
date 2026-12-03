#ifndef _H_GATHER_DATA_HANDLER_M
#define _H_GATHER_DATA_HANDLER_M
#include "FreeRTOS.h"
//存储采集的原始数据结构体
typedef struct GatherData{
	u8 temp;
	u8 humi;
	u16 smoke;
	u16 sunshine;
	u8 raidrop;
	
} GatherData;


//其实和上面一样,但是以后有可能不一样. 所以分别定义
typedef struct GatherTargetData{
	u8 temp;
	u8 humi;
	u16 smoke;
	u16 sunshine;
	u8 raidrop;
} GatherTargetData;


void dataHandler(GatherData *data);

//通过串口打印处理后的数据
void printTargetData(void);




#endif