#ifndef BEEP_H
#define BEEP_H
#include "stm32f10x.h"

//使用位带操作
#define BEEP PBout(8)
//初始化
void beep_init(void);
//业务函数

#endif
