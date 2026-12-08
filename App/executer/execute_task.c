#include "execute_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "led.h"
#include "beep.h"
#include "THdata.h"
#include "GatherDataHandlerMemory.h"
#include "config_store.h"


#define EXECUTE_TASK_NAME "execute_task"
#define EXECUTE_TASK_STACK_DEPTH 128
#define EXECUTE_TASK_PRIORITY 5


void showContrl();
void alarmContrl();
void alarmOff();
void airContrl();
void curtainContrl();

TaskHandle_t executeHandler;

extern GatherTargetData targetData;

THData thData;//阈值数据结构体

//从 g_config 刷新阈值（开机和配置变化时调用）
void executeReloadThreshold(void)
{
    thData.state       = g_config.threshold.state;
    thData.tempMax     = g_config.threshold.tempMax;
    thData.humiMax     = g_config.threshold.humiMax;
    thData.smokeMax    = g_config.threshold.smokeMax;
    thData.sunshineMax = g_config.threshold.sunshineMax;
}

void executeInit(){

    //开机使用从EEPROM加载的配置初始化阈值
    executeReloadThreshold();
   
    //LCD 初始化【下周 一/二】

    //初始化 led
    led_init();
    //初始化 蜂鸣器
    beep_init();

}

void start_execute_fun(void* params){
    //每秒钟 闪烁一次
    while (1)
    {
        u8 state=  thData.state;
        //第一bit位置是不是1
        if (state&0x01) showContrl();       
        if (state&0x02) alarmContrl(); else alarmOff();  //关闭告警时主动熄灭
        if (state&0x04) airContrl();        
        if (state&0x08) curtainContrl();
        
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    

}

void createExecuteTask(void){
    //创建心跳任务
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_execute_fun,
							EXECUTE_TASK_NAME,
							(configSTACK_DEPTH_TYPE)EXECUTE_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)EXECUTE_TASK_PRIORITY,
							&executeHandler);	
							 
	if(x_result== pdPASS) printf("create execute task success!\r\n");

    
}


void showContrl(){
    //后续完成代码 -- lvgl布局 渲染 数据的显示
}
void alarmContrl(){
    //进行各种阈值的判断
    if (targetData.temp>thData.tempMax) LED1=0; else LED1=1;
    if (targetData.humi>thData.humiMax) LED2=0; else LED2=1;   
    if (targetData.smoke>thData.smokeMax)  LED3=0; else LED3=1;
    if (targetData.sunshine>thData.sunshineMax) LED4=0; else LED4=1;
    if (targetData.raidrop==0) LED5=0; else LED5=1;
    //让蜂鸣器做出决策
    if (targetData.temp>thData.tempMax||
        targetData.humi>thData.humiMax||
        targetData.smoke>thData.smokeMax||
        targetData.sunshine>thData.sunshineMax|| 
        targetData.raidrop==0    
    )
    {
       // BEEP=1;
    }else{
        BEEP=0;
    }

}
/* 告警关闭：熄灭所有告警灯并关蜂鸣器（LED低电平点亮，置1熄灭） */
void alarmOff(){
    LED1=1; LED2=1; LED3=1; LED4=1; LED5=1;
    BEEP=0;
}
void airContrl(){
    //红外 --红外发射器



}
void curtainContrl(){
    /*
        方案一:
            电机(直流) + 限位传感器

        方案二:
           买现成     
    
    */



}