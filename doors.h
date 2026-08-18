#ifndef DOORS_H
#define DOORS_H
#include <stdbool.h>
#include <stdint.h>

extern bool doors_open;
extern uint32_t doors_closed_at;

// doors.c decides nothing — fsm.c calls these when it wants the doors moved
void doors_open_now(void);
void doors_hold(void);          // restart the hold from now
void doors_close_now(void);
bool doors_hold_expired(void);

#endif
