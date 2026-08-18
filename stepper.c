#include "stepper.h"
#include "servo.h"
#include "tick.h"
#include <avr/io.h>

#define INDICATOR_STEPS_PER_FLOOR 750

static uint8_t in_bit[4] = { PA1, PA3, PA5, PA7 };   // IN1-IN4, all on PORTA

static uint8_t half_step[8][4] = {
    {1,0,0,1}, {0,0,0,1}, {0,0,1,1}, {0,0,1,0},
    {0,1,1,0}, {0,1,0,0}, {1,1,0,0}, {1,0,0,0},
};

static int16_t indicator_position = 0; // where the indicator ACTUALLY is (step count so far)

static int16_t servo_to_indicator_position(void){
    // which floor-pair is the cabin currently between?
    uint8_t lower = 0;
    for (uint8_t f = 0; f < 3; f++) {
        if (OCR1B >= servo_angle[f] && OCR1B <= servo_angle[f+1]) { lower = f; break; }
    }

    uint16_t floor_bottom = servo_angle[lower];        // servo angle of the gap's lower floor
    uint16_t floor_top    = servo_angle[lower + 1];    // servo angle of the gap's upper floor

    uint16_t gap_size          = floor_top - floor_bottom;   // how wide this gap is, in servo ticks
    uint16_t distance_into_gap = OCR1B - floor_bottom;       // how far into it the cabin has come

    int16_t zone_start = lower * INDICATOR_STEPS_PER_FLOOR;  // where this floor's zone starts on the dial

    // same fraction of the gap, expressed in indicator steps instead of servo ticks
    int16_t steps_into_zone = (int32_t)distance_into_gap * INDICATOR_STEPS_PER_FLOOR / gap_size;

    return zone_start + steps_into_zone;
}

void stepper_init(void){
    // Configure pins as outputs
    DDRA |= (1<<PA1) | (1<<PA3) | (1<<PA5) | (1<<PA7);
    // Set initial state of the stepper motor pins to LOW
    PORTA &= ~(1<<PA1) & ~(1<<PA3) & ~(1<<PA5) & ~(1<<PA7); 

    // servo_init() already restored OCR1B from EEPROM — the needle stayed put
    // during power-off, so we derive where it is from where the cabin is
    indicator_position = servo_to_indicator_position();
}

void update_stepper(void){
    static uint8_t step_index = 0;  
    static uint32_t last_step = 0;               // when the last real step happened
    const int step_delay = 1;                    // ms between steps
    
    /* Convert the servo's position into the stepper's coordinate system */
    int16_t indicator_position_ref_servo = servo_to_indicator_position();

    if (indicator_position == indicator_position_ref_servo) return;   // already indicating the right floor
    if (ticks - last_step < step_delay) return;            // not time for another step yet
    last_step = ticks;

    // Move indicator one step in the right direction
    if (indicator_position < indicator_position_ref_servo) {
        if (step_index == 7) step_index = 0;   // was at the last row — wrap to the first
        else                  step_index++;     // otherwise just move forward one
        indicator_position++;
    } else {
        if (step_index == 0) step_index = 7;   // was at the first row — wrap to the last
        else                  step_index--;     // otherwise just move backward one
        indicator_position--;
    }

    // activate and deactivates coils based on the current step
    for (uint8_t coil = 0; coil < 4; coil++) {
        if (half_step[step_index][coil]) PORTA |= (1 << in_bit[coil]);
        else                               PORTA &= ~(1 << in_bit[coil]);
    }
}