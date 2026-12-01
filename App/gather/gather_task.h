#ifndef GATHER_TASK
#define GATHER_TASK
#include "stm32f10x.h"
#include "system.h"


//1.心跳任务的涉及的外设初始化
void gatherInit(void);

//2.创建心跳任务
void createGatherTask(void);

#endif
