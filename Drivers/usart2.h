#ifndef __USART2_H
#define __USART2_H

#include "stm32f10x.h"

#define USART2_BUFF_LEN 200 //接收缓冲区最大容量

extern u8  USART2_RX_BUFF[USART2_BUFF_LEN]; //接收缓冲区
extern u16 USART2_RX_LEN;                   //已接收数据长度
extern u8  USART2_RX_FLAG;                  //接收完成标志：0=未完成，1=完成

void USART2_Init(u32 bound);              //初始化USART2（TX=PD5，RX=PD6，需完全重映射）
void USART2_SendData(const u8 *buf, u16 len); //按长度发送数据（支持二进制，适合与ESP32通信）
void USART2_SendString(const char *str);  //通过USART2发送字符串

#endif