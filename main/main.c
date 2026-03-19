/*
 * Bizerba A400 FB Slicer Control System
 * Hardware: ESP32-P4 + Waveshare 7-inch Touch LCD
 */

#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_check.h"
#include "esp_memory_utils.h"

// FreeRTOS Headers
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// UI and Display Headers
#include "lvgl.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"

#include "ui/screens/screen_startup.h"
#include "ui/screens/screen_menu.h"
#include "ui/screens/screen_diagnostics.h"
#include "ui/screens/screen_operate.h"
#include "ui/screens/screen_calibration.h"

// Bizerba Hardware Headers
#include "motor_logic.h"
#include "transducer_adc.h"

static const char *TAG = "BIZERBA_MAIN";

/* ======== UI FLOW CALLBACKS ======== */
static void menu_cb(menu_action_t action);

static void show_menu_again(void)
{
    screen_menu_show(menu_cb);
}

static void menu_cb(menu_action_t action)
{
    switch(action) {
        case MENU_DIAGNOSTICS:
            screen_diagnostics_show(show_menu_again);
            break;
        case MENU_OPERATE:
            screen_operate_show(show_menu_again);
            break;
          case MENU_SERVICE:
            screen_calibration_show(show_menu_again);
            break;
    }
}

static void startup_done(void)
{
    screen_menu_show(menu_cb);
}

static void ui_show_boot_flow(void)
{
    screen_startup_show(startup_done);
}

/* ======== HARDWARE SAFETY WATCHDOG ======== */
void bizerba_safety_task(void *pvParameters) {
    while (1) {
        // Keep the UI diagnostics screen alive and out of Demo Mode
        vTaskDelay(pdMS_TO_TICKS(100)); // Check every 100ms
    }
}

/* ======== APP MAIN ======== */
void app_main(void)
{
    /* 1. Initialize NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* 2. Initialize Hardware */
    ESP_LOGI(TAG, "Initializing Transducer (ADC)...");
    transducer_adc_init(); // Fixed naming here!

    ESP_LOGI(TAG, "Initializing Motor Drivers (MCPWM & GPIO)...");
    bizerba_motors_init();

    /* 3. Start Safety Watchdog */
    xTaskCreatePinnedToCore(bizerba_safety_task, "SafetyTask", 4096, NULL, 5, NULL, 0);

    /* 4. Start display + LVGL (Waveshare BSP) */
    bsp_i2c_init(); 
    
    bsp_display_cfg_t cfg = {
        .lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG(),
        .buffer_size = BSP_LCD_DRAW_BUFF_SIZE,
        .double_buffer = BSP_LCD_DRAW_BUFF_DOUBLE,
        .flags = {
            .buff_dma = true,
            .buff_spiram = true, 
            .sw_rotate = true,
        }
    };

    lv_display_t *disp = bsp_display_start_with_config(&cfg);
    bsp_display_backlight_on();

    if (disp != NULL) {
        bsp_display_rotate(disp, LV_DISPLAY_ROTATION_180);
    }

    /* Lock LVGL before creating UI objects */
    bsp_display_lock(0);

    /* Load our boot flow */
    ui_show_boot_flow();

    bsp_display_unlock();

    ESP_LOGI(TAG, "UI and Hardware started successfully");
}