#include "screen_operate.h"
#include "motor_logic.h"
#include "lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stddef.h>
#include <stdio.h>

// --- Premium Industrial Color Palette ---
#define BG_COLOR          lv_color_hex(0x0B0F19) 
#define CARD_COLOR        lv_color_hex(0x161C24) 
#define CARD_BORDER       lv_color_hex(0x2A3441) 
#define TEXT_MAIN         lv_color_hex(0xF8FAFC) 
#define TEXT_DIM          lv_color_hex(0x94A3B8)
#define COLOR_START       lv_color_hex(0x10B981) 
#define COLOR_START_PR    lv_color_hex(0x059669) 
#define COLOR_STOP        lv_color_hex(0xEF4444) 
#define COLOR_STOP_PR     lv_color_hex(0xDC2626)
#define COLOR_ACCENT      lv_color_hex(0x3B82F6) 

// --- Shared Variables from motor_logic.c ---
extern int ui_thickness_val; 
extern int ui_feed_speed_val;
extern int batch_count;

static operate_back_cb_t g_back_cb = NULL;
static lv_obj_t * lbl_count = NULL;
static lv_obj_t * bar_load = NULL;
static lv_obj_t * lbl_thickness_val = NULL;
static lv_obj_t * lbl_speed_val = NULL;

static TaskHandle_t slice_task_handle = NULL;

// --- Slicing Background Task ---
static void slicing_task(void *pvParameters) {
    while(1) {
        run_slice_cycle(); 
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

// --- Slider Callbacks ---
static void thickness_slider_cb(lv_event_t * e) {
    lv_obj_t * slider = lv_event_get_target(e);
    ui_thickness_val = (int)lv_slider_get_value(slider);
    lv_label_set_text_fmt(lbl_thickness_val, "%d %%", ui_thickness_val);
}

static void speed_slider_cb(lv_event_t * e) {
    lv_obj_t * slider = lv_event_get_target(e);
    ui_feed_speed_val = (int)lv_slider_get_value(slider);
    lv_label_set_text_fmt(lbl_speed_val, "%d %%", ui_feed_speed_val);
}

// --- Button Events ---
static void start_btn_event_cb(lv_event_t * e) {
    if (slice_task_handle == NULL) {
        xTaskCreate(slicing_task, "slice_task", 4096, NULL, 5, &slice_task_handle);
    }
}

static void stop_btn_event_cb(lv_event_t * e) {
    if (slice_task_handle != NULL) {
        vTaskDelete(slice_task_handle);
        slice_task_handle = NULL;
    }
    emergency_stop_all_motors();
}

static void back_btn_event_cb(lv_event_t * e) {
    stop_btn_event_cb(NULL); 
    if (g_back_cb) g_back_cb(); 
}

// --- Public Update Function (Called from Main loop) ---
void operate_update_stats(int slice_count, int load_percent) {
    if (lbl_count) lv_label_set_text_fmt(lbl_count, "%04d", slice_count);
    if (bar_load) lv_bar_set_value(bar_load, load_percent, LV_ANIM_ON);
}

// --- Style Helpers ---
static void apply_card_style(lv_obj_t * obj) {
    lv_obj_set_style_bg_color(obj, CARD_COLOR, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, 16, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(obj, CARD_BORDER, LV_PART_MAIN);
}

static void apply_btn_style(lv_obj_t * btn, lv_color_t def_col, lv_color_t pr_col) {
    lv_obj_set_style_bg_color(btn, def_col, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(btn, 12, LV_PART_MAIN);
    lv_obj_set_style_bg_color(btn, pr_col, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_translate_y(btn, 4, LV_PART_MAIN | LV_STATE_PRESSED); 
}

// --- Screen Builder ---
void screen_operate_show(operate_back_cb_t back_cb) {
    g_back_cb = back_cb;
    
    lv_obj_t * scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, BG_COLOR, LV_PART_MAIN);

    // 1. Header
    lv_obj_t * header = lv_obj_create(scr);
    lv_obj_set_size(header, 1024, 80);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, CARD_COLOR, LV_PART_MAIN);
    lv_obj_set_style_border_side(header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_border_width(header, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(header, CARD_BORDER, LV_PART_MAIN);
    lv_obj_set_style_radius(header, 0, LV_PART_MAIN);

    lv_obj_t * btn_back = lv_btn_create(header);
    lv_obj_set_size(btn_back, 140, 50);
    lv_obj_align(btn_back, LV_ALIGN_LEFT_MID, 20, 0);
    apply_btn_style(btn_back, CARD_BORDER, lv_color_hex(0x1A222C));
    lv_obj_add_event_cb(btn_back, back_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * lbl_back = lv_label_create(btn_back);
    lv_label_set_text(lbl_back, LV_SYMBOL_LEFT " MENU");
    lv_obj_center(lbl_back);

    lv_obj_t * lbl_title = lv_label_create(header);
    lv_label_set_text(lbl_title, "AUTOMATIC PRODUCTION");
    lv_obj_set_style_text_color(lbl_title, TEXT_MAIN, LV_PART_MAIN);
    lv_obj_center(lbl_title);

    // 2. Control Card (Left Side)
    lv_obj_t * ctrl_card = lv_obj_create(scr);
    lv_obj_set_size(ctrl_card, 480, 480);
    lv_obj_align(ctrl_card, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    apply_card_style(ctrl_card);

    // Slice Count
    lv_obj_t * lbl_c_head = lv_label_create(ctrl_card);
    lv_label_set_text(lbl_c_head, "TOTAL SLICES");
    lv_obj_set_style_text_color(lbl_c_head, TEXT_DIM, LV_PART_MAIN);
    lv_obj_align(lbl_c_head, LV_ALIGN_TOP_LEFT, 20, 20);

    lbl_count = lv_label_create(ctrl_card);
    lv_label_set_text(lbl_count, "0000");
    lv_obj_set_style_text_color(lbl_count, COLOR_ACCENT, LV_PART_MAIN);
    lv_obj_align(lbl_count, LV_ALIGN_TOP_LEFT, 20, 45);

    // THICKNESS SLIDER
    lv_obj_t * lbl_thick_title = lv_label_create(ctrl_card);
    lv_label_set_text(lbl_thick_title, "SLICE THICKNESS");
    lv_obj_set_style_text_color(lbl_thick_title, TEXT_DIM, LV_PART_MAIN);
    lv_obj_align(lbl_thick_title, LV_ALIGN_TOP_LEFT, 20, 115);

    lbl_thickness_val = lv_label_create(ctrl_card);
    lv_label_set_text_fmt(lbl_thickness_val, "%d %%", ui_thickness_val);
    lv_obj_set_style_text_color(lbl_thickness_val, TEXT_MAIN, LV_PART_MAIN);
    lv_obj_align(lbl_thickness_val, LV_ALIGN_TOP_RIGHT, -20, 115);

    lv_obj_t * sld_thick = lv_slider_create(ctrl_card);
    lv_obj_set_size(sld_thick, 400, 30);
    lv_obj_align(sld_thick, LV_ALIGN_TOP_MID, 0, 155);
    lv_slider_set_value(sld_thick, ui_thickness_val, LV_ANIM_OFF);
    lv_obj_add_event_cb(sld_thick, thickness_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // FEED SPEED SLIDER
    lv_obj_t * lbl_speed_title = lv_label_create(ctrl_card);
    lv_label_set_text(lbl_speed_title, "FEED SPEED / ADVANCE");
    lv_obj_set_style_text_color(lbl_speed_title, TEXT_DIM, LV_PART_MAIN);
    lv_obj_align(lbl_speed_title, LV_ALIGN_TOP_LEFT, 20, 235);

    lbl_speed_val = lv_label_create(ctrl_card);
    lv_label_set_text_fmt(lbl_speed_val, "%d %%", ui_feed_speed_val);
    lv_obj_set_style_text_color(lbl_speed_val, TEXT_MAIN, LV_PART_MAIN);
    lv_obj_align(lbl_speed_val, LV_ALIGN_TOP_RIGHT, -20, 235);

    lv_obj_t * sld_speed = lv_slider_create(ctrl_card);
    lv_obj_set_size(sld_speed, 400, 30);
    lv_obj_align(sld_speed, LV_ALIGN_TOP_MID, 0, 275);
    lv_slider_set_value(sld_speed, ui_feed_speed_val, LV_ANIM_OFF);
    lv_obj_add_event_cb(sld_speed, speed_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // Motor Load Bar
    lv_obj_t * lbl_load_title = lv_label_create(ctrl_card);
    lv_label_set_text(lbl_load_title, "MOTOR LOAD");
    lv_obj_set_style_text_color(lbl_load_title, TEXT_DIM, LV_PART_MAIN);
    lv_obj_align(lbl_load_title, LV_ALIGN_BOTTOM_LEFT, 20, -65);

    bar_load = lv_bar_create(ctrl_card);
    lv_obj_set_size(bar_load, 420, 40);
    lv_obj_align(bar_load, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(bar_load, lv_color_hex(0x222B36), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar_load, COLOR_ACCENT, LV_PART_INDICATOR);

    // 3. Action Buttons (Right Side)
    lv_obj_t * btn_start = lv_btn_create(scr);
    lv_obj_set_size(btn_start, 470, 225);
    lv_obj_align(btn_start, LV_ALIGN_TOP_RIGHT, -20, 100);
    apply_btn_style(btn_start, COLOR_START, COLOR_START_PR);
    lv_obj_add_event_cb(btn_start, start_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * lbl_start = lv_label_create(btn_start);
    lv_label_set_text(lbl_start, LV_SYMBOL_PLAY " START CYCLE");
    lv_obj_center(lbl_start);

    lv_obj_t * btn_stop = lv_btn_create(scr);
    lv_obj_set_size(btn_stop, 470, 225);
    lv_obj_align(btn_stop, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    apply_btn_style(btn_stop, COLOR_STOP, COLOR_STOP_PR);
    lv_obj_add_event_cb(btn_stop, stop_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * lbl_stop = lv_label_create(btn_stop);
    lv_label_set_text(lbl_stop, LV_SYMBOL_STOP " EMERGENCY STOP");
    lv_obj_center(lbl_stop);

    lv_screen_load(scr);
}