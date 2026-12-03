#include "config_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "usart3.h"
#include "config_store.h"
#include "execute_task.h"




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
            u8 ret = ConfigStore_ParseAndSave(buff);//解析JSON并与上次配置比较
            printf("msg: %s\r\n",buff);

            if (ret == CONFIG_RESULT_CHANGED)
            {
                executeReloadThreshold();                 //刷新阈值，立即生效
                USART3_SendString("config saved ok\r\n"); //告知上位机：已保存
                printf("config saved ok\r\n");
            }
            else if (ret == CONFIG_RESULT_SAME)
            {
                USART3_SendString("config no change\r\n"); //告知上位机：与上次相同
                printf("config no change\r\n");
            }
            else
            {
                USART3_SendString("config parse error\r\n");
                printf("config parse error: %d\r\n", ret);
            }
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
