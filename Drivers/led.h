#ifndef LED_H
#define LED_H
#include "stm32f10x.h"
#include "system.h"

//使用位带操作
#define LED1 PFout(0)
#define LED2 PFout(1)
#define LED3 PFout(2)
#define LED4 PFout(3)
#define LED5 PFout(4)
#define LED6 PFout(5)
#define LED7 PFout(6)
#define LED8 PFout(7)

//初始化函数
void led_init(void);

#endif
