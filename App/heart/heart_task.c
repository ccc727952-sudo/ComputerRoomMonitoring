#include "heart_task.h"
#include "FreeRTOS.h"
#include "task.h"


#define HEART_TASK_NAME "heart_task"
#define HEART_TASK_STACK_DEPTH 128
#define HEART_TASK_PRIORITY 5

TaskHandle_t heartHandler;

int heartState = 1;

//1.心跳任务的涉及的外设初始化
/*
    硬件心跳：产品是否正常运行
        1.使用一个led灯 闪烁频率不同 代表不同的工作模式  ---[设备体积很小] 
        2.使用多个不同 颜色的灯 表示工作状态
    和产品使用说明书对应。    
    
    PC13 作为一个心跳灯 
        1.正常工作模式 每秒闪烁一次
        2.故障异常  灯常亮

*/

void heartInit(){
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);

    //编写 PC13 初始化程序
    GPIO_InitTypeDef initDef;
    initDef.GPIO_Mode=GPIO_Mode_Out_PP;
    initDef.GPIO_Speed=GPIO_Speed_50MHz;
    initDef.GPIO_Pin=GPIO_Pin_13;
    GPIO_Init(GPIOC,&initDef);
    //默认不亮
    GPIO_SetBits(GPIOC,GPIO_Pin_13);
}

void start_heart_fun(void* params){
    //每秒钟 闪烁一次
    while (1)
    {
        if (heartState)
        {
            LED = !LED;
        }else{
            //故障 --常亮
            LED =0;
        }
        

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    

}

void createHeartTask(void){
    //创建心跳任务
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_heart_fun,
							HEART_TASK_NAME,
							(configSTACK_DEPTH_TYPE)HEART_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)HEART_TASK_PRIORITY,
							&heartHandler);	
							 
	if(x_result== pdPASS) printf("create heart task success!\r\n");

    
}
