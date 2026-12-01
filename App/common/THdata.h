#ifndef _TH_DATA_H
#define _TH_DATA_H
#include "system.h"
#include "SysTick.h"
//采集数据
typedef struct THData
{

    /*
        state：
            窗帘 空调 告警 显示
             0    0    0   0
    
    */

	u8 state;//表示四个状态
	u8 tempMax;
	u8 humiMax;
	u16 smokeMax;
	u16 sunshineMax;
} THData;
#endif