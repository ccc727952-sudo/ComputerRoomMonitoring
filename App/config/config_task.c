#include "config_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "usart3.h"
#include "config_store.h"




#define CONFIG_TASK_NAME "config_task"
#define CONFIG_TASK_STACK_DEPTH 256
#define CONFIG_TASK_PRIORITY 5

TaskHandle_t configHandler;
extern QueueHandle_t configQueuehandler;

void configInit(){
    ConfigStore_Init();//初始化EEPROM并加载配置（首次上电写入默认值）
    ConfigStore_Print();//打印从EEPROM读到的配置
    USART3_Init(115200);
}

void start_config_fun(void* params){
    // 从队列中接收数据
    char buff[USART3_MSG_LEN];

    while (1)
    {
        BaseType_t res =  xQueueReceive(configQueuehandler,buff,portMAX_DELAY);// 从队列中接收数据
        if (res==pdPASS)
        {
            u8 ret = ConfigStore_ParseAndSave(buff);//解析JSON并保存到EEPROM
            printf("msg: %s\r\n",buff);
            if (ret == 0) printf("config saved ok\r\n");
            else          printf("config parse error: %d\r\n", ret);
        }
        

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    

}

void createConfigTask(void){
    //创建配置任务
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_config_fun,
							CONFIG_TASK_NAME,
							(configSTACK_DEPTH_TYPE)CONFIG_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)CONFIG_TASK_PRIORITY,
							&configHandler);	
							 
	if(x_result== pdPASS) printf("create config task success!\r\n");

    
}
