#ifndef __USART3_H
#define __USART3_H

#include "stm32f10x.h"

#define USART3_BUFF_LEN 200 //接收缓冲区最大容量
#define USART3_MSG_LEN 200  //队列消息项长度（含结束符）

extern u8  USART3_RX_BUFF[USART3_BUFF_LEN]; //接收缓冲区
extern u16 USART3_RX_LEN;                  //已接收数据长度
extern u8  USART3_RX_FLAG;                 //接收完成标志：0=未完成，1=完成

void USART3_Init(u32 bound);
void USART3_SendString(char *str);//通过USART3发送字符串

#endif