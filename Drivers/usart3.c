#include "usart3.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>
#include <string.h>


extern QueueHandle_t configQueuehandler;

/*******************************************************************************
* 函 数 名         : USART3_Init
* 函数功能		   : 初始化USART3（PC10=TX，PC11=RX，部分重映射）
* 输    入         : bound:串口波特率
* 输    出         : 无
*******************************************************************************/
void USART3_Init(u32 bound)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    /* 1. 时钟：GPIOB(用于默认引脚说明，此处实际用GPIOC)、AFIO、USART3 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    /* 2. USART3 部分重映射：TX=PC10, RX=PC11 */
    GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, ENABLE);

    /* 3. TX = PC10，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* 4. RX = PC11，浮空输入（或上拉输入） */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* 5. USART3 参数：8N1，无流控 */
    USART_InitStructure.USART_BaudRate            = bound;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &USART_InitStructure);

    /* 6. NVIC：USART3 中断 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 7. 开启接收中断，使能 USART3 */
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART3, ENABLE);
}


u8  USART3_RX_BUFF[USART3_BUFF_LEN]; //接收缓冲区
u16 USART3_RX_LEN = 0;               //已接收数据长度
u8  USART3_RX_FLAG = 0;              //接收完成标志：0=未完成，1=完成


/*******************************************************************************
* 函 数 名         : USART3_SendString
* 函数功能		   : 通过USART3阻塞式发送一个字符串
* 输    入         : str:要发送的字符串（以结束符结尾）
* 输    出         : 无
*******************************************************************************/
void USART3_SendString(char *str)
{
    while(*str)
    {
        USART_SendData(USART3, (u8)(*str++));
        while(USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
    }
}


/*******************************************************************************
* 函 数 名         : USART3_IRQHandler
* 函数功能		   : USART3接收中断，收到回车换行后把整帧数据发到配置队列
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3, USART_IT_RXNE) == SET)
    {
        u8 data = USART_ReceiveData(USART3); //读取数据并清除 RXNE 中断标志

        if(USART3_RX_FLAG == 0) //接收未完成，继续接收
        {
            if(data == 0x0A) //收到换行符 \n，判定一帧结束
            {
                //若前一个字节是回车符 \r（0x0D），则将其从缓冲区中剔除
                if(USART3_RX_LEN > 0 && USART3_RX_BUFF[USART3_RX_LEN - 1] == 0x0D)
                {
                    USART3_RX_LEN--;
                }
                USART3_RX_FLAG = 1; //接收完成


                // 处理 USART3_RX_BUFF 中的 USART3_RX_LEN 个字节
                if(USART3_RX_FLAG == 1){
                    BaseType_t pxHigherPriorityTaskWoken=pdFALSE;
                    char msg_buf[USART3_MSG_LEN];
                    u16 len = USART3_RX_LEN;
                    if(len >= USART3_MSG_LEN) len = USART3_MSG_LEN - 1; // 防止越界
                    memcpy(msg_buf, USART3_RX_BUFF, len);
                    msg_buf[len] = '\0';
                    // 队列按值复制整个数组，不再只复制指针
                    BaseType_t res = xQueueSendToBackFromISR(configQueuehandler, msg_buf, &pxHigherPriorityTaskWoken);//发送到队列
                    if (res==pdPASS)
                    {
                        USART3_RX_LEN=0;
                        USART3_RX_FLAG=0;
                        memset(USART3_RX_BUFF, 0, USART3_BUFF_LEN);
                    }     
                    // 4. 若高优先级任务被唤醒，触发任务切换
                    portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);
                    }


            
            }
            else if(USART3_RX_LEN < USART3_BUFF_LEN)
            {
                USART3_RX_BUFF[USART3_RX_LEN] = data; //存入缓冲区
                USART3_RX_LEN++;
            }
            else
            {
                USART3_RX_FLAG = 1; //超出缓冲区容量，强制结束
            }
        }
    }
}


