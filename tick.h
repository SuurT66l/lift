#ifndef TICK_H
#define TICK_H
#include <stdint.h>

extern volatile uint32_t ticks;

void tick_init(void);
#endif