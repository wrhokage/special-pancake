#pragma once
#include "lvgl.h"

typedef void (*sharpen_back_cb_t)(void);

void screen_sharpen_show(sharpen_back_cb_t back_cb);
