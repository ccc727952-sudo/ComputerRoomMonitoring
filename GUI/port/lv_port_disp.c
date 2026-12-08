#include "lv_port_disp.h"
#include "lcd.h"

/*----------------------------------------------------------
 * LVGL 显示接口移植（LVGL 8.3）
 * 屏幕：ST7789  240x320  RGB565（SPI）
 * 刷新方式：单缓冲局部刷新，一次最多 240 x 20 像素
 * 注意：lv_conf.h 中需配置 LV_COLOR_16_SWAP 1（SPI 屏要求大端字节序）
 *---------------------------------------------------------*/

#define LCD_W           240     /* 屏幕宽度 */
#define LCD_H           320     /* 屏幕高度 */
#define DISP_BUF_LINES  20      /* 缓冲区行数，占用 240*20*2 = 9.6KB RAM */

static lv_disp_draw_buf_t draw_buf_dsc;
static lv_color_t buf_1[LCD_W * DISP_BUF_LINES];
static lv_disp_drv_t disp_drv;

/* LVGL 把一块区域渲染好之后回调这里，把像素搬到屏幕上 */
static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    int32_t x1 = area->x1;
    int32_t y1 = area->y1;
    int32_t x2 = area->x2;
    int32_t y2 = area->y2;

    /* 设置显存写入窗口 */
    lcd_set_window((uint16_t)x1, (uint16_t)y1, (uint16_t)x2, (uint16_t)y2);

    /* 分块发送像素数据（lcd_write_datan 单次长度参数为 uint16_t） */
    {
        uint32_t total_bytes = (uint32_t)(x2 - x1 + 1) * (uint32_t)(y2 - y1 + 1) * 2;
        const uint8_t *p = (const uint8_t *)color_p;

        while (total_bytes > 0)
        {
            uint16_t chunk = (total_bytes > 0xFFFF) ? 0xFFFF : (uint16_t)total_bytes;
            lcd_write_datan(p, chunk);
            p += chunk;
            total_bytes -= chunk;
        }
    }

    /* 通知 LVGL 刷新完成 */
    lv_disp_flush_ready(drv);
}

void lv_port_disp_init(void)
{
    /* 屏幕硬件初始化（SPI + 复位 + ST7789 寄存器序列 + 清屏） */
    lcd_init();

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
