#include "led.h"
#include "systick.h"

//初始化函数
void led_init(void){
    //1.时钟使能
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF,ENABLE);

    //2.GPIO初始化
    GPIO_InitTypeDef gpioDef;
    gpioDef.GPIO_Mode = GPIO_Mode_Out_PP;
    gpioDef.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3
     | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
    gpioDef.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOF, &gpioDef);

    //3.默认8颗灯都不亮
    LED1=1;LED2=1;LED3=1;LED4=1;
    LED5=1;LED6=1;LED7=1;LED8=1;

}
