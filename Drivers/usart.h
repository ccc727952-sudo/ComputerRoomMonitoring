#ifndef USART_H
#define USART_H
#include "stm32f10x.h"

#define BUFF_LEN 200 //数组最大容量是200个字节
extern u8 RX_BUFF[BUFF_LEN]; //申明字节数据-用于转串口发送的数据
extern u8 RX_LEN; // 接收到数据的长度，默认为0
extern u8 RX_FLAG; // 接收数据的标志位，默认为0表示接收未完成，1表示接收完成

//初始化函数
void usart_init(u32 baudRate);


#endif
