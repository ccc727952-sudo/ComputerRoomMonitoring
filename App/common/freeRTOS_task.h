#ifndef FREERTOS_TASK_H
#define FREERTOS_TASK_H
#include "stm32f10x.h"
#include "heart_task.h"
#include "gather_task.h"
#include "execute_task.h"
#include "config_task.h"
#include "gui_task.h"

//1.系统的主入口
void freertos_start(void);

#endif
