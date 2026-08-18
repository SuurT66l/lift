#include "led_panel.h"
#include "fsm.h"
#include "doors.h"
#include <avr/io.h>

// all four LEDs sit on PORTD
#define LED_DOWN   PD0   // travelling down
#define LED_UP     PD1   // travelling up
#define LED_SHUT   PD2   // red:   doors closed
#define LED_OPEN   PD3   // green: doors open

void led_panel_init(void){
    DDRD |= (1<<LED_DOWN) | (1<<LED_UP) | (1<<LED_SHUT) | (1<<LED_OPEN);   // all outputs
}

void update_leds(void){
    // direction indicators
    if (direction == MOVING_UP)   PORTD |= (1<<LED_UP);   else PORTD &= ~(1<<LED_UP);
    if (direction == MOVING_DOWN) PORTD |= (1<<LED_DOWN); else PORTD &= ~(1<<LED_DOWN);

    // door status — driven by the FSM, not a physical switch
    if (!doors_open) { PORTD |= (1<<LED_SHUT); PORTD &= ~(1<<LED_OPEN); }
    else             { PORTD &= ~(1<<LED_SHUT); PORTD |= (1<<LED_OPEN); }
}