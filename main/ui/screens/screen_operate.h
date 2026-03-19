#ifndef SCREEN_OPERATE_H
#define SCREEN_OPERATE_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

// This line fixes the 'unknown type name operate_back_cb_t' error
typedef void (*operate_back_cb_t)(void);

void screen_operate_show(operate_back_cb_t back_cb);
void operate_update_stats(int slice_count, int load_percent);

#ifdef __cplusplus
}
#endif

#endif // SCREEN_OPERATE_H