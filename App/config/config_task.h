#ifndef CONFIG_TASK
#define CONFIG_TASK
#include "stm32f10x.h"




//1.心跳任务的涉及的外设初始化
void configInit(void);

//2.创建心跳任务
void createConfigTask(void);

#endif
