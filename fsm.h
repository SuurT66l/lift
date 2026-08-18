#ifndef FSM_H
#define FSM_H
#include <stdbool.h>
#include <stdint.h>

enum lift_direction { IDLE, MOVING_UP, MOVING_DOWN };

extern enum lift_direction direction;

// buttons are the only way in: the request set itself is private to fsm.c
void request_floor(uint8_t floor);
void request_up(uint8_t floor);
void request_down(uint8_t floor);
void update_fsm(void);

#endif