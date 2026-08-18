#include <avr/io.h>
#include <avr/interrupt.h>
#include "tick.h"
#include "servo.h"
#include "stepper.h"
#include "keypad.h"
#include "fsm.h"
#include "hall_buttons.h"
#include "led_panel.h"  
#include "buzzer.h"

// F_CPU (16 MHz internal oscillator) is defined by the Makefile, not here

void home_lift(void){
    target_position = FLOOR_0_ANGLE;
    while (OCR1B != FLOOR_0_ANGLE) {
        update_servo();
        update_stepper();
    }
}

int main(void){
    tick_init();
    servo_init();
    keypad_init();
    stepper_init();
    hall_buttons_init();
    led_panel_init();
    #ifdef BONUS_SOUND
        buzzer_init();
    #endif
    sei();

    home_lift();
    
    while(1){
        char key = read_key();
        if (key >= '0' && key <= '3') {
            request_floor(key - '0');
        }
        check_hall_buttons();
        
        update_fsm();                 // owns the doors too — see service_doors() in fsm.c
        update_servo();
        save_servo_position();
        update_stepper();
        update_leds();
        #ifdef BONUS_SOUND
                update_buzzer();
        #endif
    }
    return 0;
}