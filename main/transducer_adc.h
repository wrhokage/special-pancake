#ifndef TRANSDUCER_ADC_H
#define TRANSDUCER_ADC_H

#include <stdint.h>

/**
 * @brief Initializes the ADC hardware for the GE4 Carriage Transducer.
 * Configures GPIO 31 as an analog input on ADC Unit 1.
 */
void transducer_adc_init(void);

/**
 * @brief Reads the raw 12-bit value from the ADC.
 * @return Raw ADC value (0 to 4095), or -1 if the read fails.
 */
int get_transducer_raw(void);

/**
 * @brief Calculates the carriage position in millimeters.
 * Uses calibration constants to map voltage to physical distance.
 * @return Current position in mm (float).
 */
float get_current_pos_mm(void);

/**
 * @brief Reads the transducer load specifically for the motor logic adaptive slicing.
 * @return Raw ADC value representing motor resistance/load.
 */
int transducer_read_load(void);

#endif // TRANSDUCER_ADC_H