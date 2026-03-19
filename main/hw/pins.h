#pragma once

/* ===== Motor driver pins (BTS7960, single direction) ===== */
typedef struct {
    int ren;    // enable
    int rpwm;   // speed PWM
} motor_pins_t;

/* ---- Motors ---- */
#define M1_CARRIAGE_REN   46
#define M1_CARRIAGE_RPWM  47

#define M2_CONVEYOR_REN   48
#define M2_CONVEYOR_RPWM  49

#define M3_DEPOSIT_REN    50
#define M3_DEPOSIT_RPWM   51

#define M4_THICK_REN      52
#define M4_THICK_RPWM     2

#define M5_CHAIN_REN      4
#define M5_CHAIN_RPWM     28

#define M6_DEFLECT_REN    30
#define M6_DEFLECT_RPWM   31

/* ===== Knife ===== */
#define GPIO_KNIFE_ENABLE 53
