#ifndef SERVO_H
#define SERVO_H
#include <stdint.h>

#define FLOOR_0_ANGLE 1100   // MOVED here — now visible to every file, not just servo.c
#define FLOOR_1_ANGLE 2200
#define FLOOR_2_ANGLE 3100
#define FLOOR_3_ANGLE 4000

extern volatile uint16_t target_position;
extern uint16_t servo_angle[4];

void servo_init(void);
void update_servo(void);
void save_servo_position(void);

#endif