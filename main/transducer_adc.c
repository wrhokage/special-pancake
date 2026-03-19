#include "transducer_adc.h"
#include "bizerba_pins.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "TRANSDUCER_ADC";

static adc_oneshot_unit_handle_t adc1_handle;

// --- CALIBRATION CONSTANTS ---
// Adjust these based on your specific machine's physical limits
static const int ADC_MIN_VAL = 200;    // Raw value when Carriage is at HOME (0mm)
static const int ADC_MAX_VAL = 3800;   // Raw value when Carriage is at FULL EXTENSION
static const float TRACK_LENGTH_MM = 400.0; // Total travel distance of the carriage

void transducer_adc_init(void) {
    ESP_LOGI(TAG, "Initializing ADC for GE4 Transducer (GPIO 31)...");

    // 1. Initialize ADC Unit 1
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    // 2. Configure Channel 0 (GPIO 31)
    // We use 12dB attenuation to handle the full 0-3.3V range
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12, 
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_0, &config));

    ESP_LOGI(TAG, "GE4 Transducer ADC initialized successfully.");
}

int get_transducer_raw(void) {
    int adc_raw = 0;
    // Read raw data from ADC_UNIT_1_CH_0
    esp_err_t res = adc_oneshot_read(adc1_handle, ADC_CHANNEL_0, &adc_raw);
    if (res != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read ADC value!");
        return -1;
    }
    return adc_raw;
}

float get_current_pos_mm(void) {
    int raw = get_transducer_raw();
    if (raw < 0) return 0.0f;

    // Safety: Constrain raw value within calibration limits
    if (raw < ADC_MIN_VAL) raw = ADC_MIN_VAL;
    if (raw > ADC_MAX_VAL) raw = ADC_MAX_VAL;

    // Linear mapping: (raw - min) / (max - min) * distance
    float percentage = (float)(raw - ADC_MIN_VAL) / (float)(ADC_MAX_VAL - ADC_MIN_VAL);
    float position_mm = percentage * TRACK_LENGTH_MM;

    return position_mm;
}