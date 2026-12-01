#include "freeRTOS_task.h"
#include "FreeRTOS.h"
#include "task.h"


#define START_TASK_NAME "start_task"
#define START_TASK_STACK_DEPTH 128
#define START_TASK_PRIORITY 5

TaskHandle_t startHandler;



void start_task_fun(void* params){
    taskENTER_CRITICAL();//进入临界区（关中断）
    //初始化各种任务需要用的外设
    heartInit();//初始化心跳任务的外设
    gatherInit();//初始化采集任务的外设
    executeInit();//初始化执行任务的外设

    //创建各种任务
    createHeartTask();
    createGatherTask();
    createExecuteTask();
    taskEXIT_CRITICAL();// 退出临界区（开中断）
    vTaskDelete(NULL);
}

void freertos_start(void){
    //创建一个任务 完成其他子任务的初始化
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_task_fun,
							START_TASK_NAME,
							(configSTACK_DEPTH_TYPE)START_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)START_TASK_PRIORITY,
							&startHandler);	
							 
	if(x_result== pdPASS) printf("create start task success!\r\n");

    
    //任务调度：将时间片轮转到任务中
    vTaskStartScheduler();

}
