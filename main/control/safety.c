#include "safety.h"
#include "driver/gpio.h"
#include "esp_log.h"

// Define the GPIOs for the Bizerba A 400 safety chain
#define GPIO_ESTOP       10  // Example Pins
#define GPIO_GUARD_LEFT  11
#define GPIO_GUARD_RIGHT 12

static const char *TAG = "SAFETY";

void safety_init(void) {
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << GPIO_ESTOP) | (1ULL << GPIO_GUARD_LEFT) | (1ULL << GPIO_GUARD_RIGHT),
        .pull_down_en = 0,
        .pull_up_en = 1
    };
    gpio_config(&io_conf);
    ESP_LOGI(TAG, "Safety Interlocks Initialized");
}

bool safety_is_ok(void) {
    // In a real Bizerba, these are usually Normally Closed (NC) for safety
    // So logic high (1) means the circuit is closed/safe.
    bool estop = gpio_get_level(GPIO_ESTOP);
    bool guards = gpio_get_level(GPIO_GUARD_LEFT) && gpio_get_level(GPIO_GUARD_RIGHT);
    
    return (estop && guards);
}