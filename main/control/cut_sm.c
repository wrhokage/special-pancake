#include "cut_sm.h"
#include "motion.h"
#include "esp_log.h"

static cut_status_t status = { .state = CUT_IDLE, .running = false };
static cut_config_t config = { 0 };

void cut_sm_init(cut_status_cb_t cb) {
    status.state = CUT_IDLE;
}

void cut_sm_set_config(const cut_config_t *cfg) {
    if (cfg) config = *cfg;
}

void cut_sm_start(void) {
    status.running = true;
    status.state = CUT_BLADE_SPINUP;
}

void cut_sm_stop(void) {
    status.running = false;
    status.state = CUT_IDLE;
    blade_set(false);
}

void cut_sm_tick_10ms(void) {
    if (!status.running) return;

    switch (status.state) {
        case CUT_BLADE_SPINUP:
            blade_set(true);
            status.state = CUT_WAIT_FOR_ENTRY;
            break;
        case CUT_WAIT_FOR_ENTRY:
            if (gpio_get_level(TRANS_CARR_START) == 0) status.state = CUT_PRESSURE_FEED;
            break;
        case CUT_PRESSURE_FEED:
            table_set_speed(config.conveyor_speed_pct);
            status.state = CUT_WAIT_FOR_EXIT;
            break;
        case CUT_WAIT_FOR_EXIT:
            if (gpio_get_level(TRANS_CARR_STOP) == 0) {
                status.slice_count++;
                status.state = (status.slice_count >= config.batch_target) ? CUT_DONE : CUT_WAIT_FOR_ENTRY;
            }
            break;
        case CUT_DONE:
            cut_sm_stop();
            break;
        default: break;
    }
}

cut_status_t cut_sm_get_status(void) { return status; }