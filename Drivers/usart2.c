#include "usart2.h"
#include <string.h>

#define USART2_TX_TIMEOUT 0x000FFFFF //发送等待超时计数，防止串口异常时死等

static u8 s_rx_ring[USART2_RX_RING_SIZE]; //接收环形缓冲区
static volatile u16 s_rx_head = 0;        //中断写入位置
static volatile u16 s_rx_tail = 0;        //任务读取位置

/*
 * USART2 初始化
 * 引脚：TX = PD5（复用推挽输出），RX = PD6（浮空输入）
 * 注意：STM32F103 的 USART2 默认引脚是 PA2/PA3，
 *       使用 PD5/PD6 必须开启完全重映射 GPIO_Remap_USART2
 */
void USART2_Init(u32 bound)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    /* 1. 时钟：GPIOD 与 AFIO 在 APB2，USART2 在 APB1 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    /* 2. USART2 完全重映射：TX=PD5，RX=PD6 */
    GPIO_PinRemapConfig(GPIO_Remap_USART2, ENABLE);

    /* 3. TX = PD5，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* 4. RX = PD6，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* 5. USART2 参数：8N1，无流控，收发模式 */
    USART_InitStructure.USART_BaudRate            = bound;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &USART_InitStructure);

    /* 6. NVIC：抢占优先级 5（与 USART3 一致，便于后续调用 FreeRTOS 的 FromISR 接口） */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 7. 开启接收中断，使能 USART2 */
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART2, ENABLE);
}

/*
 * 等待 USART2 某个标志位变为目标状态
 * 返回 0：等待成功；返回 1：超时（串口未初始化/硬件异常时避免死循环）
 */
static u8 USART2_WaitFlag(uint16_t flag, FlagStatus status)
{
    u32 timeout = USART2_TX_TIMEOUT;

    while(USART_GetFlagStatus(USART2, flag) == status)
    {
        if(--timeout == 0) return 1;
    }
    return 0;
}

/*
 * 按长度发送一段数据（支持含 0x00 的二进制数据，适合与 ESP32 通信）
 * buf：数据首地址；len：要发送的字节数
 */
void USART2_SendData(const u8 *buf, u16 len)
{
    u16 i;

    if(buf == NULL || len == 0) return;

    for(i = 0; i < len; i++)
    {
        if(USART2_WaitFlag(USART_FLAG_TXE, RESET)) return; //等发送寄存器空
        USART_SendData(USART2, buf[i]);
    }

    /* 等待最后一个字节真正发送完毕（TC），保证 ESP32 端收到完整帧 */
    USART2_WaitFlag(USART_FLAG_TC, RESET);
}

/* 通过USART2发送一个字符串（自动计算长度，遇到 '\0' 结束） */
void USART2_SendString(const char *str)
{
    if(str == NULL) return;

    USART2_SendData((const u8 *)str, (u16)strlen(str));
}

/* 接收中断：每个字节都写入环形缓冲区，连续多行回复不会丢数据 */
void USART2_IRQHandler(void)
{
    if(USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
    {
        u8 data = USART_ReceiveData(USART2); //读取数据并清除 RXNE 标志
        u16 next = (u16)((s_rx_head + 1) % USART2_RX_RING_SIZE);

        if(next != s_rx_tail) //缓冲区未满才写入
        {
            s_rx_ring[s_rx_head] = data;
            s_rx_head = next;
        }
    }
}

/* 环形缓冲区中可读字节数 */
u16 USART2_RxAvailable(void)
{
    return (u16)((s_rx_head + USART2_RX_RING_SIZE - s_rx_tail) % USART2_RX_RING_SIZE);
}

/* 从环形缓冲区读一个字节：1=读到，0=无数据 */
u8 USART2_ReadByte(u8 *data)
{
    if(data == NULL || s_rx_head == s_rx_tail) return 0;

    *data = s_rx_ring[s_rx_tail];
    s_rx_tail = (u16)((s_rx_tail + 1) % USART2_RX_RING_SIZE);
    return 1;
}

/* 清空接收缓冲区（丢弃所有未读数据） */
void USART2_FlushRx(void)
{
    s_rx_tail = s_rx_head;
}