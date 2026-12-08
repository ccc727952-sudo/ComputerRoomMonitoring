#ifndef GUI_TASK_H
#define GUI_TASK_H

#include "stm32f10x.h"

//1. GUI任务涉及的外设初始化（LCD + LVGL + 界面创建）
void guiInit(void);

//2.创建GUI显示任务
void createGuiTask(void);

#endif
