#include "stm32f10x.h"
#include "system.h"
#include "FreeRTOS.h"
#include "task.h"
#include "usart.h"
#include "freeRTOS_task.h"
#include "systick.h"


int main()
{
	// 初始化
	systick_init();
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	usart_init(115200);

	//一切的功能从这里开始
	freertos_start();	
}

