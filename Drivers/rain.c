#include "rain.h"


void rain_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RAIN_PORT_RCC,ENABLE);
	
	GPIO_InitStructure.GPIO_Pin=RAIN_PIN;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPD;//下拉输入	
	GPIO_Init(RAIN_PORT,&GPIO_InitStructure); 	 
	GPIO_SetBits(RAIN_PORT,RAIN_PIN); 
	

}





