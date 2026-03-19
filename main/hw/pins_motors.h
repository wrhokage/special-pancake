#pragma once

// ===== Motor driver pins (BTS7960) =====
typedef struct {
    int ren, len, rpwm, lpwm;
} motor_pins_t;

#define M1_CARRIAGE_REN   46
//#define M1_CARRIAGE_LEN   47
#define M1_CARRIAGE_RPWM  47
//#define M1_CARRIAGE_LPWM  49

#define M2_CONVEYOR_REN   48
//#define M2_CONVEYOR_LEN   31
#define M2_CONVEYOR_RPWM  49
//#define M2_CONVEYOR_LPWM  13

#define M3_DEPOSIT_REN    50
//#define M3_DEPOSIT_LEN    36
#define M3_DEPOSIT_RPWM   51
//#define M3_DEPOSIT_LPWM   29

#define M4_THICK_REN      52
#define M4_THICK_LEN      4
#define M4_THICK_RPWM     2
#define M4_THICK_LPWM     3

#define M5_CHAIN_REN      5
#define M5_CHAIN_LEN      28
#define M5_CHAIN_RPWM     29
#define M5_CHAIN_LPWM     30

#define M6_DEFLECT_REN    31
//#define M6_DEFLECT_LEN    5
#define M6_DEFLECT_RPWM   32
//#define M6_DEFLECT_LPWM   10   // change if GPIO10 not broken out

// ===== Tach inputs =====
//#define TACH_M1_CARRIAGE  16
//#define TACH_M2_CONVEYOR  17
//#define TACH_M3_DEPOSIT   18
//#define TACH_M4_THICK     19
//#define TACH_M5_CHAIN     20
//#define TACH_M6_DEFLECT   21

// ===== Thermal NC loops =====
//#define THERM_M1_CARRIAGE 22
//#define THERM_M2_CONVEYOR 23
//#define THERM_M3_DEPOSIT  24
//#define THERM_M4_THICK    25
//#define THERM_M5_CHAIN    26
//#define THERM_M6_DEFLECT  27

// ===== Reserved =====
#define I2C_SDA_PIN        7
#define I2C_SCL_PIN        8
