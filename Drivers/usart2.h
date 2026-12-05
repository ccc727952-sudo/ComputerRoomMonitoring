#ifndef __USART2_H
#define __USART2_H

#include "stm32f10x.h"

#define USART2_RX_RING_SIZE 256 //接收环形缓冲区大小（必须是2的幂）

u16  USART2_RxAvailable(void);   //环形缓冲区中可读字节数
u8   USART2_ReadByte(u8 *data);  //读一个字节：1=读到，0=无数据
void USART2_FlushRx(void);       //清空接收缓冲区

void USART2_Init(u32 bound);              //初始化USART2（TX=PD5，RX=PD6，需完全重映射）
void USART2_SendData(const u8 *buf, u16 len); //按长度发送数据（支持二进制，适合与ESP32通信）
void USART2_SendString(const char *str);  //通过USART2发送字符串

#endif