#include "servo.h"
#include "storage.h"
#include "tick.h"
#include <avr/io.h>

// Three-zone speed ramp. "Edge" means whichever end of the trip is nearer — the cabin
// eases away from where it started and eases into where it's going.
#define SLOW_ZONE_WIDTH  150   // servo ticks from an edge that count as "arriving/leaving"
#define MID_ZONE_WIDTH   400   // ...and where the transition zone ends
#define SLOW_STEP_MS       6   // ms per servo tick in each zone — bigger is slower
#define MID_STEP_MS        3
#define CRUISE_STEP_MS     1

#define POSITION_SAVE_INTERVAL_MS 250
     
uint16_t servo_angle[4] = {FLOOR_0_ANGLE, FLOOR_1_ANGLE, FLOOR_2_ANGLE, FLOOR_3_ANGLE}; // 0-3 floors
volatile uint16_t target_position = FLOOR_0_ANGLE; // where the platform should head right now(or where it should start from)

void servo_init(void){
    TCCR1A = 0;
    TCCR1B = 0;

    TCCR1A |= (1 << WGM11); TCCR1B |= (1 << WGM12) | (1 << WGM13); //FAST PWM, TOP = ICR1
    TCCR1A |= (1 << COM1B1); // clear OC1B on compare match, set OC1B at BOTTOM (non-inverting mode)
    ICR1 = 39999; //Set the top value for the PWM - length of the pulse(20 ms)
    DDRB |= (1 << PB6);

    uint16_t saved = load_position();
    if (saved < FLOOR_0_ANGLE || saved > FLOOR_3_ANGLE) saved = FLOOR_0_ANGLE;  // blank/corrupt
    OCR1B = saved;

    TCCR1B |= (1 << CS11);  //Set prescaler to 8 (PWM output begins here)
}

// rate-limited so we don't hammer the EEPROM while the cabin is moving
void save_servo_position(void){
    static uint32_t last_save = 0;
    if (ticks - last_save < POSITION_SAVE_INTERVAL_MS) return;
    last_save = ticks;
    save_position(OCR1B);
}

// how far apart two servo positions are, whichever way round they are
static int distance_between(uint16_t a, uint16_t b){
    return (a < b) ? (b - a) : (a - b);
}

void update_servo(void){
    static uint32_t last_step = 0;
    static uint16_t previous_target = 0;
    static uint16_t trip_start_position = 0;   // servo position where THIS trip began

    if (OCR1B == target_position) return;

    // new target? remember where we're starting from
    if (target_position != previous_target) {
        trip_start_position = OCR1B;
        previous_target = target_position;
    }

    int distance_to_target  = distance_between(OCR1B, target_position);
    int distance_from_start = distance_between(OCR1B, trip_start_position);

    // distance to whichever end of the trip is closer — small near BOTH ends
    int nearest_edge_distance = (distance_from_start < distance_to_target)
                                  ? distance_from_start
                                  : distance_to_target;

    int step_delay;
    if (nearest_edge_distance < SLOW_ZONE_WIDTH)     step_delay = SLOW_STEP_MS;
    else if (nearest_edge_distance < MID_ZONE_WIDTH) step_delay = MID_STEP_MS;
    else                                             step_delay = CRUISE_STEP_MS;

    if (ticks - last_step < step_delay) return;
    last_step = ticks;

    if (OCR1B < target_position) OCR1B += 1;
    else                          OCR1B -= 1;
}