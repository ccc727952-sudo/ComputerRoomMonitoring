#include "gui_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "system.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "GatherDataHandlerMemory.h"


#define GUI_TASK_NAME "gui_task"
#define GUI_TASK_STACK_DEPTH 768        /* LVGL 初始化+渲染需要较大的栈(3KB) */
#define GUI_TASK_PRIORITY 4             /* 低于采集/配置等任务（优先级5） */

#define GUI_TASK_TICK_MS        5       /* LVGL 事务处理周期 */
#define GUI_REFRESH_INTERVAL_MS 500     /* 界面数据刷新周期 */

TaskHandle_t guiHandler;

extern GatherTargetData targetData;     /* 处理后的目标数据（定义在 GatherDataHandlerMemory.c） */

/* 界面控件句柄 */
static lv_obj_t *label_temp;            /* 温度值 */
static lv_obj_t *label_humi;            /* 湿度值 */
static lv_obj_t *label_smoke;           /* 烟雾值 */
static lv_obj_t *label_sunshine;        /* 光照值 */
static lv_obj_t *label_raindrop;        /* 雨滴状态 */

/* 创建一个带标题+单位的数据行，返回数值标签句柄 */
static lv_obj_t *gui_create_data_row(lv_obj_t *parent, const char *title,
                                     const char *unit, lv_coord_t y)
{
    lv_obj_t *label_title = lv_label_create(parent);
    lv_label_set_text(label_title, title);
    lv_obj_align(label_title, LV_ALIGN_TOP_LEFT, 10, y);

    lv_obj_t *label_value = lv_label_create(parent);
    lv_obj_set_style_text_font(label_value, &lv_font_montserrat_28, 0);
    lv_label_set_text(label_value, "--");
    lv_obj_align(label_value, LV_ALIGN_TOP_RIGHT, -60, y - 8);

    lv_obj_t *label_unit = lv_label_create(parent);
    lv_label_set_text(label_unit, unit);
    lv_obj_align(label_unit, LV_ALIGN_TOP_RIGHT, -10, y + 6);

    return label_value;
}

/* 创建显示界面 */
static void gui_create_ui(void)
{
    lv_obj_t *scr = lv_scr_act();

    /* 标题 */
    lv_obj_t *label_title = lv_label_create(scr);
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_28, 0);
    lv_label_set_text(label_title, "Room Monitor");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 15);

    /* 分隔线 */
    lv_obj_t *line = lv_obj_create(scr);
    lv_obj_set_size(line, 220, 2);
    lv_obj_align(line, LV_ALIGN_TOP_MID, 0, 55);

    /* 五行数据：温度 / 湿度 / 烟雾 / 光照 / 雨滴 */
    label_temp     = gui_create_data_row(scr, "Temp:",     "C",   75);
    label_humi     = gui_create_data_row(scr, "Humi:",     "%",   120);
    label_smoke    = gui_create_data_row(scr, "Smoke:",    "%",   165);
    label_sunshine = gui_create_data_row(scr, "Sunshine:", "%",   210);
    label_raindrop = gui_create_data_row(scr, "Rain:",     "",    255);
}

/* 用最新的传感器数据刷新界面 */
static void gui_update_data(void)
{
    lv_label_set_text_fmt(label_temp,     "%d",   targetData.temp);
    lv_label_set_text_fmt(label_humi,     "%d",   targetData.humi);
    lv_label_set_text_fmt(label_smoke,    "%d",   targetData.smoke);
    lv_label_set_text_fmt(label_sunshine, "%d",   targetData.sunshine);
    /* 雨滴传感器：1 表示没水，0 表示有水 */
    lv_label_set_text(label_raindrop, targetData.raidrop ? "No Rain" : "Raining");
}

//1.GUI任务的涉及的外设初始化
/*
    LCD 初始化（lcd_init）内部使用 delay_ms（vTaskDelay）做复位/出睡眠等延时，
    因此 guiInit 必须在调度器运行后、且不在临界区内调用。
    调用时机：gui_task 任务函数开头（本任务栈 2KB+，可容纳 LVGL 初始化调用链）。
*/
void guiInit(void){
    lv_init();                  //初始化LVGL内核
    lv_port_disp_init();        //初始化LCD硬件并注册LVGL显示驱动
    gui_create_ui();            //创建显示界面
}

void start_gui_fun(void* params){
    static uint32_t last_refresh = 0;

    guiInit();                          //初始化LCD + LVGL + 界面（在本任务栈中执行）

    while (1)
    {
        lv_timer_handler();                 //处理LVGL事务（渲染并刷新到LCD）

        /* 每隔 GUI_REFRESH_INTERVAL_MS 更新一次传感器数据 */
        if ((uint32_t)xTaskGetTickCount() - last_refresh >= pdMS_TO_TICKS(GUI_REFRESH_INTERVAL_MS))
        {
            last_refresh = (uint32_t)xTaskGetTickCount();
            gui_update_data();
        }

        vTaskDelay(pdMS_TO_TICKS(GUI_TASK_TICK_MS));
    }
}

void createGuiTask(void){
    //创建GUI显示任务
    BaseType_t x_result	= xTaskCreate((TaskFunction_t)start_gui_fun,
							GUI_TASK_NAME,
							(configSTACK_DEPTH_TYPE)GUI_TASK_STACK_DEPTH,
	                        NULL,
							(UBaseType_t)GUI_TASK_PRIORITY,
							&guiHandler);

	if(x_result== pdPASS) printf("create gui task success!\r\n");


}
