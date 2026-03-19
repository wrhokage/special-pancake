#pragma once
#include <stdbool.h>

void safety_init(void);
bool safety_faulted(void);
void safety_clear(void);
void safety_poll(void);
