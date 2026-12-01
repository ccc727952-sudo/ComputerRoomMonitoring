#include "gather_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "adc.h"
#include "rain.h"


#define GATHER_TASK_NAME "gather_task"
#define GATHER_TASK_STACK_DEPTH 128
#define GATHER_TASK_PRIORITY 5
#include "dht11.h"

TaskHandle_t gatherHandler;



//1.采集任务的涉及的外设初始化
void gatherInit(){
   DHT11_Init();
   ADCx_Init();
   rain_init();

}

void start_gather_fun(void* params){
    //每秒钟 闪烁一次
    while (1)
    {
//     dht11温湿度       
//            u8 temp,humi;
//            DHT11_Read_Data(&temp,&humi);
//            printf("temp=%d ,humi=%d \r\n",temp,humi);
        
       //烟雾传感器
       
        u16 value=Get_ADC_Value(ADC_Channel_7,5);
        
        printf("value=%d \r\n",value/40);
       //光敏
//        u16 value=Get_ADC_Value(ADC_Channel_8,5);
//        
//        printf("value=%d \r\n",100-(value/40));
        
				//水滴
        //没水：1  有水：0 
        //printf("rain: %d \r\n",RAIN_DATA);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    

}

void createGatherTask(void){
    //创建心跳任务
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_gather_fun,
							GATHER_TASK_NAME,
							(configSTACK_DEPTH_TYPE)GATHER_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)GATHER_TASK_PRIORITY,
							&gatherHandler);	
							 
	if(x_result== pdPASS) printf("create gather task success!\r\n");

    
}
