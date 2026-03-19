#include <stdint.h>
#include "esp_err.h"
#include "hal/mcpwm_types.h"

#include "motor_logic.h"
#include "bizerba_pins.h" 
#include "driver/mcpwm_prelude.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>

static const char *TAG = "MOTOR_LOGIC";

// =======================================================
// GLOBAL STATE VARIABLES (Read/Written by UI Screens)
// =======================================================
int g_batch_count = 0;
int g_slice_rate = 35;
int g_motor_load = 0;

// User Interface Settings
int ui_thickness_val = 50;   // Controls feed duration
int ui_feed_speed_val = 80;  // Controls feed motor PWM

// Calibration Settings
int cali_approach_ms = 100;  // Initial fast approach before slow cut
int cali_slice_ms = 300;     // Duration of the cutting phase
int cali_return_speed = 90;  // Return stroke speed percentage


// --- PWM Comparators for variable speed motors ---
static mcpwm_cmpr_handle_t mo4_compare = NULL; // Carriage
static mcpwm_cmpr_handle_t mo9_compare = NULL; // Feeding
static mcpwm_cmpr_handle_t mo3_compare = NULL; // Thickness

// Helper function to cleanly set up the Forward and Reverse pins for a motor
static void setup_motor_generator(mcpwm_oper_handle_t oper, mcpwm_cmpr_handle_t *cmp, int gpio_r, int gpio_l) {
    mcpwm_comparator_config_t cmp_config = {0};
    cmp_config.flags.update_cmp_on_tez = true;
    ESP_ERROR_CHECK(mcpwm_new_comparator(oper, &cmp_config, cmp));

    mcpwm_gen_handle_t gen_r = NULL;
    mcpwm_gen_handle_t gen_l = NULL;
    ESP_ERROR_CHECK(mcpwm_new_generator(oper, &(mcpwm_generator_config_t){.gen_gpio_num = gpio_r}, &gen_r));
    ESP_ERROR_CHECK(mcpwm_new_generator(oper, &(mcpwm_generator_config_t){.gen_gpio_num = gpio_l}, &gen_l));

    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(gen_r, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(gen_r, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, *cmp, MCPWM_GEN_ACTION_LOW)));

    ESP_ERROR_CHECK(mcpwm_generator_set_force_level(gen_l, 0, true)); // Force reverse low to prevent braking
}

void bizerba_motors_init(void) {
    ESP_LOGI(TAG, "Initializing Direct GPIOs for Motors & Sensors...");

    // 1. Configure Hardware Enables & Relays (Outputs)
    gpio_config_t io_out = {
        .pin_bit_mask = (1ULL<<MO4_CARRIAGE_EN) | (1ULL<<MO9_FEEDING_EN) | (1ULL<<MO3_THICKNESS_EN) | (1ULL<<MO7_KNIFE_RELAY),
        .mode = GPIO_MODE_OUTPUT,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_out));

    // 2. Configure Sensors (Inputs with internal Pull-Ups for Negative Triggers)
    gpio_config_t io_in = {
        .pin_bit_mask = (1ULL<<MO9_ENDSTOP_FRONT) | (1ULL<<MO9_ENDSTOP_REAR),
        .mode = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_ENABLE, 
    };
    ESP_ERROR_CHECK(gpio_config(&io_in));

    // Enable motor drivers by default
    gpio_set_level(MO4_CARRIAGE_EN, 1);
    gpio_set_level(MO9_FEEDING_EN, 1);
    gpio_set_level(MO3_THICKNESS_EN, 1);

    // 3. Setup high-speed PWM for the BTS7960 drivers
    mcpwm_timer_handle_t timer0 = NULL;
    mcpwm_timer_config_t timer_conf = {
        .group_id = 0, 
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = 1000000, 
        .period_ticks = 20000, 
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
    };
    ESP_ERROR_CHECK(mcpwm_new_timer(&timer_conf, &timer0));

    mcpwm_operator_config_t oper_conf = { .group_id = 0 };
    mcpwm_oper_handle_t oper0 = NULL, oper1 = NULL, oper2 = NULL;

    // MO4: Carriage Operator
    ESP_ERROR_CHECK(mcpwm_new_operator(&oper_conf, &oper0));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper0, timer0));
    setup_motor_generator(oper0, &mo4_compare, MO4_CARRIAGE_R, MO4_CARRIAGE_L);

    // MO9: Feeding Operator
    ESP_ERROR_CHECK(mcpwm_new_operator(&oper_conf, &oper1));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper1, timer0));
    setup_motor_generator(oper1, &mo9_compare, MO9_FEEDING_R, MO9_FEEDING_L);

    // MO3: Thickness Operator
    ESP_ERROR_CHECK(mcpwm_new_operator(&oper_conf, &oper2));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper2, timer0));
    setup_motor_generator(oper2, &mo3_compare, MO3_THICKNESS_R, MO3_THICKNESS_L);

    // Start Timer
    ESP_ERROR_CHECK(mcpwm_timer_enable(timer0));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer0, MCPWM_TIMER_START_NO_STOP));
}

void set_motor_speed(int motor_pin, int speed_pct) {
    uint32_t duty = (abs(speed_pct) * 20000) / 100;
    if (duty > 20000) duty = 20000;

    if (motor_pin == MO4_CARRIAGE_R && mo4_compare) mcpwm_comparator_set_compare_value(mo4_compare, duty);
    else if (motor_pin == MO9_FEEDING_R && mo9_compare) mcpwm_comparator_set_compare_value(mo9_compare, duty);
    else if (motor_pin == MO3_THICKNESS_R && mo3_compare) mcpwm_comparator_set_compare_value(mo3_compare, duty);
}

void update_thickness_motor(int setting) {
    gpio_set_level(MO3_THICKNESS_EN, setting > 0 ? 1 : 0);
}

void emergency_stop_all_motors(void) {
    // 1. Cut Hardware Enables & Relays
    gpio_set_level(MO7_KNIFE_RELAY, 0); 
    gpio_set_level(MO4_CARRIAGE_EN, 0); 
    gpio_set_level(MO9_FEEDING_EN, 0);
    gpio_set_level(MO3_THICKNESS_EN, 0);
    
    // 2. Cut PWM signals
    if (mo4_compare) mcpwm_comparator_set_compare_value(mo4_compare, 0);
    if (mo9_compare) mcpwm_comparator_set_compare_value(mo9_compare, 0);
    if (mo3_compare) mcpwm_comparator_set_compare_value(mo3_compare, 0);
    
    ESP_LOGE(TAG, "EMERGENCY STOP TRIGGERED!");
}

// =======================================================
// COMMERCIAL SINE MOTION PROFILE (Dynamic UI Integration)
// =======================================================
void run_slice_cycle(void) {
    const int STEPS = 20;            
    const int MAX_PWM_PCT = 85;      
    const int MIN_PWM_PCT = 30;      

    // 1. DYNAMIC FAST APPROACH
    // Brings the meat quickly up to the blade before cutting begins
    if (cali_approach_ms > 0) {
        set_motor_speed(MO4_CARRIAGE_R, 90);
        vTaskDelay(pdMS_TO_TICKS(cali_approach_ms));
    }

    // 2. DYNAMIC FORWARD CUT (Sinusoidal Acceleration/Deceleration mapped to UI Setting)
    int step_delay = cali_slice_ms / STEPS;
    if (step_delay < 1) step_delay = 1; // Safegaurd against zero

    for (int i = 0; i <= STEPS; i++) {
        float pos = (float)i / STEPS;
        float speed_modifier = sin(pos * M_PI); 
        
        int current_pwm = (speed_modifier * MAX_PWM_PCT);
        if (current_pwm < MIN_PWM_PCT) current_pwm = MIN_PWM_PCT;

        set_motor_speed(MO4_CARRIAGE_R, current_pwm);
        vTaskDelay(pdMS_TO_TICKS(step_delay));
    }

    // 3. MICRO PAUSE (Cleanly finish the cut to prevent fiber tearing)
    set_motor_speed(MO4_CARRIAGE_R, 0);
    vTaskDelay(pdMS_TO_TICKS(20));

    // 4. DYNAMIC FAST RETURN (Mapped to UI Setting)
    set_motor_speed(MO4_CARRIAGE_L, cali_return_speed); 
    vTaskDelay(pdMS_TO_TICKS(400)); // Simulated time-based return for now
    set_motor_speed(MO4_CARRIAGE_L, 0);

    // 5. DYNAMIC FEED ADVANCE (Using UI Variables)
    // Ensures motor has enough torque to push meat (minimum 30% PWM)
    int active_feed_speed = (ui_feed_speed_val > 30) ? ui_feed_speed_val : 30;
    
    // Calculates how long to run feed motor based on thickness slider (0-100 mapped to ms)
    int feed_duration_ms = (ui_thickness_val * 2) + 20; 

    set_motor_speed(MO9_FEEDING_R, active_feed_speed);
    vTaskDelay(pdMS_TO_TICKS(feed_duration_ms)); 
    set_motor_speed(MO9_FEEDING_R, 0);

    // Update Telemetry for the operator screen
    g_batch_count++;
    g_motor_load = rand() % 15 + 20; // Replace with actual ADC reading when ready
}