#include "gather_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "adc.h"
#include "rain.h"
#include "GatherDataHandlerMemory.h"


#define GATHER_TASK_NAME "gather_task"
#define GATHER_TASK_STACK_DEPTH 128
#define GATHER_TASK_PRIORITY 5
#include "dht11.h"

TaskHandle_t gatherHandler;

extern GatherTargetData targetData;//处理后的目标数据（定义在 GatherDataHandlerMemory.c）



//1.采集任务的涉及的外设初始化
void gatherInit(){
   DHT11_Init();//初始化温湿度传感器
   ADCx_Init();//初始化ADC，用于采集烟雾传感器和光照传感器
   rain_init();//初始化雨传感器

}

void start_gather_fun(void* params){
    //每秒钟 闪烁一次
    GatherData data; //把采集原始数据 封装到data里面

    while (1)
    {
        //采集温湿度
        DHT11_Read_Data(&data.temp,&data.humi);
        //烟雾传感器
        data.smoke=Get_ADC_Value(ADC_Channel_7,5);                      
        //光照传感器
        data.sunshine=Get_ADC_Value(ADC_Channel_8,5);
        //没水：1  有水：0 
        data.raidrop=RAIN_DATA;

        //调用数据处理函数处理数据
        dataHandler(&data);
        //通过串口把 targetData 发送出去
        //printTargetData();
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    

}

void createGatherTask(void){
    //创建采集任务
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_gather_fun,
							GATHER_TASK_NAME,
							(configSTACK_DEPTH_TYPE)GATHER_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)GATHER_TASK_PRIORITY,
							&gatherHandler);	
							 
	if(x_result== pdPASS) printf("create gather task success!\r\n");

    
}
