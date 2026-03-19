#include "lvgl.h"
#include "bizerba_pins.h" 
#include "motor_logic.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "UI_DIAGNOSTICS";

// Pointers to UI labels so the timer can update them
static lv_obj_t *lbl_endstop_front;
static lv_obj_t *lbl_endstop_rear;

// ==============================================================================
// MOTOR TEST CALLBACK (Hold to Run, Release to Stop)
// ==============================================================================
static void motor_test_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        ESP_LOGI(TAG, "Motor Test: PRESSED - Enabling Drivers");
        
        // 1. Enable Motor Drivers directly via ESP32 GPIOs
        gpio_set_level(MO4_CARRIAGE_EN, 1);
        gpio_set_level(MO9_FEEDING_EN, 1);
        gpio_set_level(MO3_THICKNESS_EN, 1);

        // 2. Send slow Forward PWM via ESP32-P4 hardware timer
        set_motor_speed(MO4_CARRIAGE_R, 30);
        set_motor_speed(MO9_FEEDING_R, 30);
        set_motor_speed(MO3_THICKNESS_R, 30);

    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_DEFOCUSED) {
        ESP_LOGI(TAG, "Motor Test: RELEASED - Stopping Motors");
        
        // 1. Stop PWM via ESP32-P4 hardware timer
        set_motor_speed(MO4_CARRIAGE_R, 0);
        set_motor_speed(MO9_FEEDING_R, 0);
        set_motor_speed(MO3_THICKNESS_R, 0);

        // 2. Disable Motor Drivers directly via ESP32 GPIOs
        gpio_set_level(MO4_CARRIAGE_EN, 0);
        gpio_set_level(MO9_FEEDING_EN, 0);
        gpio_set_level(MO3_THICKNESS_EN, 0);
    }
}

// ==============================================================================
// SENSOR UPDATE TIMER
// ==============================================================================
// Periodically polls the ESP32 pins to update the diagnostic screen labels
static void sensor_update_timer_cb(lv_timer_t *timer) {
    if (!lbl_endstop_front || !lbl_endstop_rear) return;

    // Read states directly from the ESP32 pins (assuming active low/pulled up)
    int front_hit = (gpio_get_level(MO9_ENDSTOP_FRONT) == 0);
    int rear_hit  = (gpio_get_level(MO9_ENDSTOP_REAR) == 0);
    
    // Update the text
    lv_label_set_text_fmt(lbl_endstop_front, "Endstop Front: %s", front_hit ? "HIT" : "CLEAR");
    lv_label_set_text_fmt(lbl_endstop_rear, "Endstop Rear: %s", rear_hit ? "HIT" : "CLEAR");

    // Apply color styling natively (LVGL v9 compatible)
    if (front_hit) {
        lv_obj_set_style_text_color(lbl_endstop_front, lv_color_hex(0xFF0000), 0); // Red
    } else {
        lv_obj_set_style_text_color(lbl_endstop_front, lv_color_hex(0x00FF00), 0); // Green
    }

    if (rear_hit) {
        lv_obj_set_style_text_color(lbl_endstop_rear, lv_color_hex(0xFF0000), 0); // Red
    } else {
        lv_obj_set_style_text_color(lbl_endstop_rear, lv_color_hex(0x00FF00), 0); // Green
    }
}

// ==============================================================================
// SCREEN BUILDER
// ==============================================================================
void screen_diagnostics_show(void (*back_cb)(void)) {
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x121417), 0); // Dark industrial background

    // --- Screen Title ---
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "HARDWARE DIAGNOSTICS");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);

    // --- Left Panel: Sensor Readouts ---
    lv_obj_t *panel_sensors = lv_obj_create(scr);
    lv_obj_set_size(panel_sensors, 340, 300);
    lv_obj_align(panel_sensors, LV_ALIGN_LEFT_MID, 40, 10);
    lv_obj_set_style_bg_color(panel_sensors, lv_color_hex(0x1E2227), 0);
    lv_obj_set_style_border_width(panel_sensors, 0, 0);

    lv_obj_t *lbl_panel_title = lv_label_create(panel_sensors);
    lv_label_set_text(lbl_panel_title, "ESP32 Sensor Status");
    lv_obj_align(lbl_panel_title, LV_ALIGN_TOP_MID, 0, 0);

    lbl_endstop_front = lv_label_create(panel_sensors);
    lv_obj_align(lbl_endstop_front, LV_ALIGN_TOP_LEFT, 10, 40);

    lbl_endstop_rear = lv_label_create(panel_sensors);
    lv_obj_align(lbl_endstop_rear, LV_ALIGN_TOP_LEFT, 10, 80);

    // --- Right Panel: Motor Test ---
    lv_obj_t *panel_motors = lv_obj_create(scr);
    lv_obj_set_size(panel_motors, 340, 300);
    lv_obj_align(panel_motors, LV_ALIGN_RIGHT_MID, -40, 10);
    lv_obj_set_style_bg_color(panel_motors, lv_color_hex(0x1E2227), 0);
    lv_obj_set_style_border_width(panel_motors, 0, 0);

    lv_obj_t *btn_test = lv_btn_create(panel_motors);
    lv_obj_set_size(btn_test, 240, 100);
    lv_obj_align(btn_test, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(btn_test, motor_test_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_set_style_bg_color(btn_test, lv_color_hex(0x2A84FF), 0);
    
    lv_obj_t *lbl_btn = lv_label_create(btn_test);
    lv_label_set_text(lbl_btn, "HOLD TO TEST\nMOTORS");
    lv_obj_set_style_text_align(lbl_btn, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(lbl_btn);

    // --- Back Button ---
    if (back_cb) {
        lv_obj_t *btn_back = lv_btn_create(scr);
        lv_obj_set_size(btn_back, 140, 60);
        lv_obj_align(btn_back, LV_ALIGN_BOTTOM_LEFT, 40, -20);
        lv_obj_add_event_cb(btn_back, (lv_event_cb_t)back_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_t *lbl_back = lv_label_create(btn_back);
        lv_label_set_text(lbl_back, "BACK");
        lv_obj_center(lbl_back);
    }

    // Create a timer to refresh the sensor panel every 100ms (10Hz)
    lv_timer_create(sensor_update_timer_cb, 100, NULL);

    lv_scr_load(scr);
}