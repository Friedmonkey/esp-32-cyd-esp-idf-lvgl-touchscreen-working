#include <stdio.h>
#include <math.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <freertos/semphr.h>

#include <esp_system.h>
#include <esp_log.h>
#include <esp_err.h>
#include <esp_check.h>

#include <lvgl.h>
#include <esp_lvgl_port.h>

#include "lcd.h"
#include "touch.h"

static const char *TAG="demo";

static lv_obj_t *scr;

// Button click callback: change background color
static void btn_color_event_cb(lv_event_t *e)
{
    lv_color_t *c = (lv_color_t *)lv_event_get_user_data(e);
    lv_obj_set_style_bg_color(scr, *c, LV_STATE_DEFAULT);
}


static void create_color_buttons()
{
    scr = lv_scr_act();

    lv_coord_t w = lv_obj_get_width(scr);
    lv_coord_t h = lv_obj_get_height(scr);

    const lv_coord_t BTN_W = 60;
    const lv_coord_t BTN_H = 40;
    const lv_coord_t SPACING = 10;

    // ----------- Perimeter buttons -----------
    lv_color_t perimeter_colors[9] = {
        lv_color_make(255,0,0), lv_color_make(0,255,0), lv_color_make(0,0,255),
        lv_color_make(255,255,0), lv_color_make(0,255,255), lv_color_make(255,0,255),
        lv_color_make(128,128,128), lv_color_make(255,128,0), lv_color_make(0,128,255)
    };

	lv_point_t positions[8] = {
		{SPACING, SPACING},                       // top-left
		{w/2 - BTN_W/2, SPACING},                // top-center
		{w - BTN_W - SPACING, SPACING},          // top-right
		{SPACING, h/2 - BTN_H/2},                // middle-left
		{w - BTN_W - SPACING, h/2 - BTN_H/2},   // middle-right
		{SPACING, h - BTN_H - SPACING},          // bottom-left
		{w/2 - BTN_W/2, h - BTN_H - SPACING},   // bottom-center
		{w - BTN_W - SPACING, h - BTN_H - SPACING} // bottom-right
	};


	for(int i=0;i<8;i++) {
		lv_obj_t *btn = lv_btn_create(scr);
		lv_obj_set_size(btn, BTN_W, BTN_H);
		lv_obj_set_pos(btn, positions[i].x, positions[i].y);

		lv_color_t *c = (lv_color_t *)malloc(sizeof(lv_color_t));
		*c = perimeter_colors[i];
		lv_obj_add_event_cb(btn, btn_color_event_cb, LV_EVENT_CLICKED, c);
	}


    // ----------- Center 3x3 grid -----------
    lv_color_t grid_colors[9] = {
        lv_color_make(200,0,0), lv_color_make(0,200,0), lv_color_make(0,0,200),
        lv_color_make(200,200,0), lv_color_make(0,200,200), lv_color_make(200,0,200),
        lv_color_make(100,100,100), lv_color_make(200,100,0), lv_color_make(0,100,200)
    };

    lv_coord_t start_x = w/2 - 1.5*(BTN_W + SPACING);
    lv_coord_t start_y = h/2 - 1.5*(BTN_H + SPACING);

	int idx = 0;
	for(int row=0; row<3; row++) {
		for(int col=0; col<3; col++) {
			lv_obj_t *btn = lv_btn_create(scr);
			lv_obj_set_size(btn, BTN_W, BTN_H);
			lv_obj_set_pos(btn, start_x + col*(BTN_W+SPACING), start_y + row*(BTN_H+SPACING));

			lv_color_t *c = (lv_color_t *)malloc(sizeof(lv_color_t)); // use malloc
			*c = grid_colors[idx++];
			lv_obj_add_event_cb(btn, btn_color_event_cb, LV_EVENT_CLICKED, c);
		}
	}
}

lv_obj_t *lbl_counter;

void ui_event_Screen(lv_event_t *e)
{
    // Empty, no longer needed
}

static esp_err_t app_lvgl_main(void)
{
    lvgl_port_lock(0);

    scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_black(), LV_STATE_DEFAULT);

    create_color_buttons();

    lvgl_port_unlock();
    return ESP_OK;
}

//static void counter_timer_cb(lv_timer_t *timer)
//{
//    static uint16_t n = 0;
//    char buf[16];
//    sprintf(buf, "%04d", n++);
//    lv_label_set_text(lbl_counter, buf);
//}


void app_main(void)
{
    esp_lcd_panel_io_handle_t lcd_io;
    esp_lcd_panel_handle_t lcd_panel;
    esp_lcd_touch_handle_t tp;
    lvgl_port_touch_cfg_t touch_cfg;
    lv_display_t *lvgl_display = NULL;
    //char buf[16];
    //uint16_t n = 0;

    ESP_ERROR_CHECK(lcd_display_brightness_init());
    ESP_ERROR_CHECK(app_lcd_init(&lcd_io, &lcd_panel));
    lvgl_display = app_lvgl_init(lcd_io, lcd_panel);
    if (lvgl_display == NULL)
    {
        ESP_LOGI(TAG, "fatal error in app_lvgl_init");
        esp_restart();
    }

    ESP_ERROR_CHECK(touch_init(&tp));
    touch_cfg.disp = lvgl_display;
    touch_cfg.handle = tp;
    lvgl_port_add_touch(&touch_cfg);

    ESP_ERROR_CHECK(lcd_display_brightness_set(75));
    ESP_ERROR_CHECK(lcd_display_rotate(lvgl_display, LV_DISPLAY_ROTATION_90));
    ESP_ERROR_CHECK(app_lvgl_main());

	//lv_timer_create(counter_timer_cb, 125, NULL); // 125 ms


    vTaskDelay(portMAX_DELAY);
}
