#include "beep.h"

//初始化
void beep_init(void){
    //1.时钟使能-PB8（在高速总线APB2）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    //2.GPIO初始化 - 推挽输出
    GPIO_InitTypeDef gpioDef;
    gpioDef.GPIO_Mode = GPIO_Mode_Out_PP;
    gpioDef.GPIO_Pin = GPIO_Pin_8;
    gpioDef.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpioDef);

    /*
1.VSCode安装插件keil
2.将UV4.exe的路径配置到VSCode的keil插件中
3.拷贝之前的项目（位带操作+滴答定时器）改名为05-Bee（中文项目名在VSCode无法烧录，但是可以编译）
4.使用VScode和keil5打开项目
5.在VSCode或直接在磁盘中新建一个目录App
6.在keil5新建你一个组，名字也叫App
7.新建文件：beep.h和beep.c（磁盘中新建需要手动同步到keil中，keil中新建会自动同步）
8.将stm32f10x.h放到CMSIS目录中
9.解决编码问题
10.写beep.h
    #ifndef BEEP_H
    #define BEEP_H
    #include "stm32f10x.h"

    //初始化
    void beep_init(void);

    #endif
11.编写beep.c

*/
}
