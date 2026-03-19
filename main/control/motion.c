#include "motion.h"
#include "driver/ledc.h"
#include "esp_log.h"

static const char *TAG = "MOTION";

/**
 * @brief Sets speed for a BTS7960 driven motor.
 * Maps IDs to the BarTender spreadsheet: https://docs.google.com/spreadsheets/d/1940VtJq3Rbm8ymtHocFIZSBFY-GDRoINLPt-BO2Do50/edit?gid=358634610#gid=358634610
 */
void motor_set_speed(int motor_id, int speed) {
    // Determine the LEDC channels (2 channels per motor)
    int rpwm_channel = (motor_id - 1) * 2;
    int lpwm_channel = rpwm_channel + 1;

    uint32_t duty = (speed < 0) ? -speed : speed;
    if (duty > 1023) duty = 1023; // 10-bit limit

    if (speed > 0) {
        // Forward (RPWM)
        ledc_set_duty(LEDC_LOW_SPEED_MODE, rpwm_channel, duty);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, lpwm_channel, 0);
    } else if (speed < 0) {
        // Reverse (LPWM)
        ledc_set_duty(LEDC_LOW_SPEED_MODE, rpwm_channel, 0);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, lpwm_channel, duty);
    } else {
        // Full Stop
        ledc_set_duty(LEDC_LOW_SPEED_MODE, rpwm_channel, 0);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, lpwm_channel, 0);
    }

    ledc_update_duty(LEDC_LOW_SPEED_MODE, rpwm_channel);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, lpwm_channel);
}