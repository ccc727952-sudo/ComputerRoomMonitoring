#include "lv_port_disp.h"
#include "lcd.h"

/*----------------------------------------------------------
 * LVGL 显示接口移植（LVGL 8.3）
 * 屏幕：ST7789  240x320  RGB565
 * 刷新方式：单缓冲局部刷新，一次最多 240 x 20 像素
 *---------------------------------------------------------*/

#define DISP_BUF_LINES  20          /* 缓冲区行数，占用 240*20*2 = 9.6KB RAM */

static lv_disp_draw_buf_t draw_buf_dsc;
static lv_color_t buf_1[LCD_W * DISP_BUF_LINES];
static lv_disp_drv_t disp_drv;

/* LVGL 把一块区域渲染好之后回调这里，把像素搬到屏幕上 */
static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    LCD_DrawArea((uint16_t)area->x1, (uint16_t)area->y1,
                 (uint16_t)area->x2, (uint16_t)area->y2,
                 (const uint16_t *)color_p);

    /* 通知 LVGL 刷新完成 */
    lv_disp_flush_ready(drv);
}

void lv_port_disp_init(void)
{
    /* 屏幕硬件初始化 */
    LCD_Init();

    /* 初始化显示缓冲区 */
    lv_disp_draw_buf_init(&draw_buf_dsc, buf_1, NULL, LCD_W * DISP_BUF_LINES);

    /* 注册显示驱动 */
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = LCD_W;
    disp_drv.ver_res  = LCD_H;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf_dsc;

    lv_disp_drv_register(&disp_drv);
}
