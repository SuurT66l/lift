#include "tick.h"
#include <avr/io.h>
#include <avr/interrupt.h>

volatile uint32_t ticks = 0; // Adds every 1ms to this variable

ISR(TIMER0_COMPA_vect) { 
    ticks++; 
}

void tick_init(void) {
    TCCR0A = 0;
    TCCR0B = 0;

    TCCR0A |= (1 << WGM01); // Set CTC mode
    TCCR0B |= (1 << CS01) | (1 << CS00); // Set prescaler to 64(250 000)
    OCR0A = 249; // Set compare value for 1ms tick
    TIMSK0 |= (1 << OCIE0A); // Enable Timer0 compare interrupt
}