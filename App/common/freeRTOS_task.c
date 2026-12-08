#include "freeRTOS_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "usart3.h"
#include "esp32_at.h"

#define START_TASK_NAME "start_task"
#define START_TASK_STACK_DEPTH 128
#define START_TASK_PRIORITY 5

TaskHandle_t startHandler;// 启动任务的句柄

QueueHandle_t configQueuehandler;// 配置消息的队列句柄

void start_task_fun(void* params){
    taskENTER_CRITICAL();//进入临界区（关中断）
    configQueuehandler =  xQueueCreate(5,USART3_MSG_LEN);// 创建配置消息的队列（每个消息项为定长字符数组）
    //初始化各种任务需要用的外设
    heartInit();//初始化心跳任务的外设
    gatherInit();//初始化采集任务的外设
    configInit();//初始化配置任务的外设（先加载EEPROM中的配置）
    executeInit();//初始化执行任务的外设（使用已加载的配置）

    //创建各种任务
    createHeartTask();//创建心跳任务
    createGatherTask();//创建采集任务
    createExecuteTask();//创建执行任务
    createConfigTask();//创建配置任务
    createWifiTask();//创建WiFi配置任务（内部完成USART2初始化+AT配置）
    createGuiTask();//创建GUI显示任务（LCD显示传感器数据）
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

/* 栈溢出钩子：任务栈不够时会进入这里，串口会打印出是哪个任务溢出 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName){
    (void)xTask;
    printf("stack overflow in task: %s\r\n", pcTaskName);
    while(1);
}

/* 内存申请失败钩子：FreeRTOS堆耗尽时会进入这里 */
void vApplicationMallocFailedHook(void){
    printf("malloc failed, heap exhausted!\r\n");
    while(1);
}
