#ifndef MOTOR_LOGIC_H
#define MOTOR_LOGIC_H

#ifdef __cplusplus
extern "C" {
#endif

// --- Function Prototypes ---
void bizerba_motors_init(void);
void emergency_stop_all_motors(void);
void set_motor_speed(int motor_pin, int speed_pct);
void update_thickness_motor(int setting);
void run_slice_cycle(void);

// --- Shared UI & Logic Variables ---
extern int ui_thickness_val; 
extern int ui_feed_speed_val;
extern int batch_count;

// --- Calibration Variables ---
extern int cali_approach_ms;
extern int cali_slice_ms;
extern int cali_return_speed;

#ifdef __cplusplus
}
#endif

#endif // MOTOR_LOGIC_H