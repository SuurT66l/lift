#include "hall_buttons.h"
#include "fsm.h"
#include <avr/io.h>

void hall_buttons_init(void){
    DDRE &= ~((1<<PE3) | (1<<PE4) | (1<<PE5));    // 3 buttons on PORTE
    PORTE |= (1<<PE3) | (1<<PE4) | (1<<PE5);      // turn on pull-ups for PORTE buttons

    DDRG &= ~(1<<PG5);                            // 1 button on PORTG
    PORTG |= (1<<PG5);                            // turn on pull-up for PORTG button

    DDRH &= ~((1<<PH3) | (1<<PH4));               // 2 buttons on PORTH
    PORTH |= (1<<PH3) | (1<<PH4);                 // turn on pull-ups for PORTH buttons
}

void check_hall_buttons(void){
    static bool was_pressed[6] = {false};

    // pins are wired in no particular order, so the index -> button mapping lives here
    // and nowhere else; pressed reads LOW because every pin has its pull-up on
    bool active_buttons[6] = {
        !(PINE & (1<<PE4)),   // 0: floor 0 UP
        !(PINE & (1<<PE5)),   // 1: floor 1 UP
        !(PING & (1<<PG5)),   // 2: floor 1 DOWN
        !(PINE & (1<<PE3)),   // 3: floor 2 UP
        !(PINH & (1<<PH3)),   // 4: floor 2 DOWN
        !(PINH & (1<<PH4))    // 5: floor 3 DOWN
    };

    if (active_buttons[0] && !was_pressed[0]) request_up(0);
    if (active_buttons[1] && !was_pressed[1]) request_up(1);
    if (active_buttons[2] && !was_pressed[2]) request_down(1);
    if (active_buttons[3] && !was_pressed[3]) request_up(2);
    if (active_buttons[4] && !was_pressed[4]) request_down(2);
    if (active_buttons[5] && !was_pressed[5]) request_down(3);

    for (uint8_t i = 0; i < 6; i++) was_pressed[i] = active_buttons[i];
}