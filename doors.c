#include "doors.h"
#include "tick.h"

#define DOOR_OPEN_DURATION_MS 3000

bool doors_open = false;
uint32_t doors_closed_at = 0;
static uint32_t door_opened_at = 0;

void doors_open_now(void){
    doors_open = true;
    door_opened_at = ticks;
}

// another passenger turned up while we were already open — start the hold again
void doors_hold(void){
    door_opened_at = ticks;
}

void doors_close_now(void){
    doors_open = false;
    doors_closed_at = ticks;
}

bool doors_hold_expired(void){
    return ticks - door_opened_at >= DOOR_OPEN_DURATION_MS;
}
