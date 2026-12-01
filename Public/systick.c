#include "systick.h"
#include "FreeRTOS.h"
#include "task.h"

extern void xPortSysTickHandler(void);
void SysTick_Handler(void)
{   
      if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
      {
        xPortSysTickHandler();
      }
}
static u8 fac_us=0;                             //us延时倍乘数
static u16 fac_ms=0;                            //ms延时倍乘数

void systick_init()
{
	u32 reload;
	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK); 
	fac_us=SystemCoreClock/1000000;         //系统还没运行，以Systick计时

	reload=SystemCoreClock/configTICK_RATE_HZ;    //configTICK_RATE_HZ=1000
	 
	fac_ms=1000/configTICK_RATE_HZ;         //系统已经运行，这就是个节拍数，用于给系统提供的延迟函数

	SysTick->CTRL|=SysTick_CTRL_TICKINT_Msk;//开启SYSTICK中断
	SysTick->LOAD=reload;                    //每1/configTICK_RATE_HZ断一次  
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk; //开启SYSTICK     
}

//延迟us，不会引起任务切换
//注意:nus的值,不要大于23860929us(最大值即2^32/fac_us@fac_us=180) 
void delay_us(u32 nus)
{       
    u32 ticks;
    u32 told,tnow,tcnt=0;
    u32 reload=SysTick->LOAD;                //LOAD的值             
    ticks=nus*fac_us;                       //需要的节拍数 
    told=SysTick->VAL;                       //刚进入时的计数器值
    while(1)
    {
        tnow=SysTick->VAL;   
        if(tnow!=told)
        {       
            if(tnow<told)tcnt+=told-tnow;    //这里注意一下SYSTICK是一个递减的计数器就可以了.
            else tcnt+=reload-tnow+told;        
            told=tnow;
            if(tcnt>=ticks)break;            //时间超过/等于要延迟的时间,则退出.
        }  
    }
}
//延时nms,其实就是对会vTaskDelay的简单封装，会引起任务调度
//nms:要延时的ms数
//nms:0~65535
void delay_ms(u32 nms)
{   
    if(xTaskGetSchedulerState()!=taskSCHEDULER_NOT_STARTED)//系统已经运行
    {       
        if(nms>=fac_ms)                      //延时的时间大于OS的最少时间周期 
        { 
            vTaskDelay(nms);            //FreeRTOS延时：vTaskDelay演示固定的时钟节拍，由于前面设定了频率为1000HZ，所以一个节拍就是1ms
        }
        nms%=fac_ms;                        //OS已经无法提供这么小的延时了,采用普通方式延时    
    }
    delay_us((u32)(nms*1000));              //普通方式延时
}
//延时nms,不会引起任务切换
//nms:要延时的ms数
void delay_xms(u32 nms)
{
    u32 i;
    for(i=0;i<nms;i++) delay_us(1000);
}
//延时ms：不会引起任务切换
//注意nms的范围
//SysTick->LOAD为24位寄存器
//对180M条件下,nms<=23860ms (最大值即2^32/fac_ms@fac_ms=180*1000) 
/*void delay_ms(u16 nms)
{                 
    u32 ticks;
    u32 told,tnow,tcnt=0;
    u32 reload=SysTick->LOAD;                //LOAD的值             
    ticks=nms*fac_ms;                       //需要的节拍数 
    told=SysTick->VAL;                       //刚进入时的计数器值
    while(1)
    {
        tnow=SysTick->VAL;   
        if(tnow!=told)
        {       
            if(tnow<told)tcnt+=told-tnow;    //这里注意一下SYSTICK是一个递减的计数器就可以了.
            else tcnt+=reload-tnow+told;        
            told=tnow;
            if(tcnt>=ticks)break;            //时间超过/等于要延迟的时间,则退出.
        }  
    }       
}*/

