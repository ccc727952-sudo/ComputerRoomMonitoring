#ifndef HEART_TASK
#define HEART_TASK
#include "stm32f10x.h"
#include "system.h"

#define LED PCout(13)

//1.心跳任务的涉及的外设初始化
void heartInit(void);

//2.创建心跳任务
void createHeartTask(void);

#endif
