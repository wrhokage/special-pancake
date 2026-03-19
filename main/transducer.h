#include "transducer_adc.h"
#include "bizerba_pins.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "TRANSDUCER_ADC";

static adc_oneshot_unit_handle_t adc1_handle;

// --- CALIBRATION VARIABLES ---
// You will need to tweak these two numbers once you see the raw output!
static const int ADC_MIN_VAL = 200;   // Raw ADC value when carriage is closest to operator (Home)
static const int ADC_MAX_VAL = 3800;  // Raw ADC value when carriage is pushed all the way out
static const float TRACK_LENGTH_MM = 400.0; // The physical length of the track in mm

void transducer_adc_init(void) {
    ESP_LOGI(TAG, "Initializing ADC for GE 4 Transducer...");

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12, // 12dB attenuation allows reading up to ~3.3V
    };
    
    // Note: You may need to verify which exact ADC channel corresponds to GPIO 31 
    // on the ESP32-P4. We will use channel 0 as a placeholder.
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_0, &config));
    
    ESP_LOGI(TAG, "Transducer ADC Initialized!");
}

int get_transducer_raw(void) {
    int adc_raw = 0;
    esp_err_t res = adc_oneshot_read(adc1_handle, ADC_CHANNEL_0, &adc_raw);
    if (res != ESP_OK) {
        ESP_LOGE(TAG, "ADC Read Failed!");
        return -1;
    }
    return adc_raw;
}

float get_current_pos_mm(void) {
    int raw = get_transducer_raw();
    if (raw < 0) return 0.0f;

    // Constrain the raw value to our calibrated minimums and maximums
    if (raw < ADC_MIN_VAL) raw = ADC_MIN_VAL;
    if (raw > ADC_MAX_VAL) raw = ADC_MAX_VAL;

    // Map the raw ADC reading to the physical length of the track
    float percentage = (float)(raw - ADC_MIN_VAL) / (float)(ADC_MAX_VAL - ADC_MIN_VAL);
    float position_mm = percentage * TRACK_LENGTH_MM;

    return position_mm;
}