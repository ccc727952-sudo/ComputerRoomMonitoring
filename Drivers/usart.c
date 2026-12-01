#include "usart.h"
#include "stdio.h"

u8 RX_BUFF[BUFF_LEN]; //申明字节数据-用于转串口发送的数据
u8 RX_LEN = 0; // 接收到数据的长度，默认为0
u8 RX_FLAG = 0; // 接收数据的标志位，默认为0表示接收未完成，1表示接收完成

//改写fputc的逻辑，将printf的字符串打印到串口中-最终到串口调试工具（字符集要一致）
int fputc(int ch,FILE *p)  //函数默认的，在使用 printf 函数时自动调用
{
	USART_SendData(USART1,(u8)ch);	
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);
	return ch;
}


//初始化函数
void usart_init(u32 baudRate){
    //1.时钟使能：GPIOA(PA10-RX-浮空输入，PA9-TX-复用推挽输出)、Usart1（APB2）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1,ENABLE);

    //2.gpio初始化：GPIOA(PA10-RX-浮空输入，PA9-TX-复用推挽输出)
    GPIO_InitTypeDef gpioDef;
    gpioDef.GPIO_Mode = GPIO_Mode_AF_PP;
    gpioDef.GPIO_Pin = GPIO_Pin_9;
    gpioDef.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpioDef);
    gpioDef.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    gpioDef.GPIO_Pin = GPIO_Pin_10;
    GPIO_Init(GPIOA, &gpioDef);

    //3.Usart初始化
    USART_InitTypeDef usartDef;
    usartDef.USART_BaudRate = baudRate;
    usartDef.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usartDef.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    usartDef.USART_Parity = USART_Parity_No;
    usartDef.USART_StopBits = USART_StopBits_1;
    usartDef.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &usartDef);

    //4.NVIC初始化
    NVIC_InitTypeDef nvicDef;
    nvicDef.NVIC_IRQChannel = USART1_IRQn; //中断通道
    nvicDef.NVIC_IRQChannelCmd = ENABLE;
    nvicDef.NVIC_IRQChannelPreemptionPriority = 2;
    nvicDef.NVIC_IRQChannelSubPriority = 2;
    NVIC_Init(&nvicDef);

    //5.启动Usart中断 + Usart
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//使能或者失能指定的 USART 中断
    USART_Cmd(USART1, ENABLE);

}

//中断服务函数：USART_IT_RXNE（收到数据不为空就会触发自动执行该函数）
void USART1_IRQHandler(void){
    if(USART_GetITStatus(USART1, USART_IT_RXNE) == SET){
        //接收串口调试工具发送回来的数据
        u8 data = USART_ReceiveData(USART1);

        if(RX_FLAG==0){//继续接收数据
            if(data == 0x0A){//数据接收完成,接收到的字节为换行符
                RX_FLAG = 1; //收到换行符结束
            }else{
                if(RX_LEN < BUFF_LEN){ // 存的字节数大于数组的长度 - 装到数组中（最多装200个字节）
                    RX_BUFF[RX_LEN] = data;
                    RX_LEN++;
                }else{
                    RX_FLAG = 1; //长度大于数组的容量
                }
            }
        }
    }
}
