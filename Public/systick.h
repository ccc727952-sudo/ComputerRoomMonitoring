#ifndef _H_SYSTICK
#define _H_SYSTICK
#include "stm32f10x.h"

//初始化滴答定时器
void systick_init(void);

//延迟us，不会引起任务切换
//注意:nus的值,不要大于23860929us(最大值即2^32/fac_us@fac_us=180) 
void delay_us(u32 nus);

//延时nms,其实就是对会vTaskDelay的简单封装，会引起任务调度
//nms:要延时的ms数
//nms:0~65535
void delay_ms(u32 nms);

//延时nms,不会引起任务切换
//nms:要延时的ms数
void delay_xms(u32 nms);
#endif
