#include "cut_sm.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "KHaD_SM";

static cut_status_t current_status = { .state = CUT_IDLE, .running = false };
static cut_config_t current_cfg = { 0 };
static cut_status_cb_t status_cb = NULL;

void cut_sm_init(cut_status_cb_t cb) {
    status_cb = cb;
    current_status.state = CUT_IDLE;
    current_status.running = false;
    current_status.slice_count = 0;
}

void cut_sm_set_config(const cut_config_t *cfg) {
    if (cfg) current_cfg = *cfg;
}

void cut_sm_start(void) {
    if (current_status.running) return;
    current_status.running = true;
    current_status.slice_count = 0;
    current_status.state = CUT_BLADE_SPINUP;
}

void cut_sm_stop(void) {
    current_status.running = false;
    current_status.state = CUT_IDLE;
    blade_set(false);
    table_set_speed(0);
}

void cut_sm_tick_10ms(void) {
    if (!current_status.running) return;

    switch (current_status.state) {
        case CUT_BLADE_SPINUP:
            blade_set(true);
            // Allow 500ms for motor contactor to engage
            vTaskDelay(pdMS_TO_TICKS(500)); 
            current_status.state = CUT_WAIT_FOR_ENTRY;
            break;

        case CUT_WAIT_FOR_ENTRY:
            // Poll Transducer START (GPIO 4)
            if (gpio_get_level(TRANS_CARR_START) == 0) {
                current_status.state = CUT_PRESSURE_FEED;
            }
            break;

        case CUT_PRESSURE_FEED:
            // Apply pressure for slicing
            table_set_speed(current_cfg.conveyor_speed_pct);
            current_status.state = CUT_WAIT_FOR_EXIT;
            break;

        case CUT_WAIT_FOR_EXIT:
            // Poll Transducer STOP (GPIO 5)
            if (gpio_get_level(TRANS_CARR_STOP) == 0) {
                table_set_speed(0);
                current_status.state = CUT_DEPOSIT_DROP;
            }
            break;

        case CUT_DEPOSIT_DROP:
            // Trigger depositing arm mechanism
            // deposit_arm_pulse(); 
            current_status.state = CUT_INDEX_STEP;
            break;

        case CUT_INDEX_STEP:
            // Pulse Spindle (Z) for thickness and Conveyor for pattern
            spindle_set_speed(25); // Advance
            vTaskDelay(pdMS_TO_TICKS(current_cfg.thickness_tenths_mm * 10)); 
            spindle_set_speed(0);
            
            current_status.slice_count++;
            current_status.state = CUT_CHECK_BATCH;
            break;

        case CUT_CHECK_BATCH:
            if (current_cfg.batch_target > 0 && current_status.slice_count >= current_cfg.batch_target) {
                current_status.state = CUT_DONE;
            } else {
                current_status.state = CUT_WAIT_FOR_ENTRY;
            }
            break;

        case CUT_DONE:
            ESP_LOGI(TAG, "Batch Complete: %lu slices", current_status.slice_count);
            cut_sm_stop();
            break;

        default:
            break;
    }

    if (status_cb) status_cb(&current_status);
}