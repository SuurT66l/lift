#include "fsm.h"
#include "servo.h"
#include "doors.h"
#include "tick.h"
#include "buzzer.h"
#include <avr/io.h>

#define DEPART_DELAY_MS 1000

// the request set and the arrival edge are the FSM's own business — nothing outside
// this file reads them, so nothing outside can steer the lift behind our back
static bool floor_request[4] = {false, false, false, false};
static bool up_request[4]    = {false, false, false, false};
static bool down_request[4]  = {false, false, false, false};
static bool just_arrived = false;   // true for exactly ONE update_fsm() call: the arrival edge

enum lift_direction direction = IDLE;   // led_panel.c and buzzer.c read this

void request_floor(uint8_t floor){ floor_request[floor] = true; }
void request_up(uint8_t floor){ if (floor < 3) up_request[floor] = true; }     // no "up" at top floor
void request_down(uint8_t floor){ if (floor > 0) down_request[floor] = true; } // no "down" at bottom floor

static void clear_request(uint8_t f){
    floor_request[f] = false;
    up_request[f] = false;
    down_request[f] = false;
}

// which floor does the current target correspond to?
static uint8_t current_floor(void){
    for (uint8_t f = 0; f < 4; f++)
        if (servo_angle[f] == target_position) return f;
    return 0;
}

// any call at all at floor f — cabin button or either hall button
static bool any_request_at(uint8_t f){
    return floor_request[f] || up_request[f] || down_request[f];
}

// is there any pending request on any floor strictly ABOVE floor f?
static bool any_request_above_floor(uint8_t f){
    for (uint8_t i = f + 1; i < 4; i++)
        if (any_request_at(i)) return true;
    return false;
}

// is there any pending request on any floor strictly BELOW floor f?
static bool any_request_below_floor(uint8_t f){
    for (int8_t i = f - 1; i >= 0; i--)
        if (any_request_at(i)) return true;
    return false;
}

// core elevator rule: should we stop at floor f while travelling in travel_dir?
static bool floor_needs_service(uint8_t f, enum lift_direction travel_dir){
    // no call at all here — never stop
    if (!any_request_at(f)) return false;

    // someone inside the cabin asked for this floor — always stop
    if (floor_request[f]) return true;

    // hall call matching our direction — they're going our way, pick them up
    if (travel_dir == MOVING_UP   && up_request[f])   return true;
    if (travel_dir == MOVING_DOWN && down_request[f]) return true;

    // turnaround: this floor HAS a call (opposite direction), and nothing pending
    // further along — so it's the furthest point of this trip, stop here
    if (travel_dir == MOVING_UP   && !any_request_above_floor(f)) return true;
    if (travel_dir == MOVING_DOWN && !any_request_below_floor(f)) return true;

    return false;
}

// scan for the NEAREST floor worth stopping at in travel_dir; commits to it if found
static bool seek_next_stop(enum lift_direction travel_dir){
    if (travel_dir == MOVING_UP) {
        for (uint8_t f = 0; f < 4; f++)
            if (servo_angle[f] > OCR1B && floor_needs_service(f, travel_dir)) {
                target_position = servo_angle[f];
                direction = travel_dir;
                return true;
            }
    } else {
        for (int8_t f = 3; f >= 0; f--)
            if (servo_angle[f] < OCR1B && floor_needs_service(f, travel_dir)) {
                target_position = servo_angle[f];
                direction = travel_dir;
                return true;
            }
    }
    return false;
}

enum lift_state {
    STATE_ARRIVING,     // touched the target on THIS call — serve the stop
    STATE_DOORS_OPEN,   // holding for passengers
    STATE_DWELL,        // doors just shut, departure delay not elapsed yet
    STATE_SCANNING      // free to choose the next stop (parked or mid-travel)
};

// derived fresh each call, never stored: the cabin position, the doors and the departure
// timer live in other modules, and a copy kept here could drift out of sync with them
static enum lift_state current_state(void){
    if (just_arrived) return STATE_ARRIVING;
    if (doors_open)   return STATE_DOORS_OPEN;
    if (ticks - doors_closed_at < DEPART_DELAY_MS) return STATE_DWELL;
    return STATE_SCANNING;
}

// Door POLICY — doors.c only actuates. Called first thing in update_fsm(), which is exactly
// where update_doors() used to sit in the main loop, so it still sees the arrival edge from
// the previous iteration rather than the one we are about to compute.
static void service_doors(void){
    uint8_t cf = current_floor();

    // --- opening triggers (only ever act when doors are currently SHUT) ---
    if (!doors_open) {
        if (just_arrived) {                     // arrived at a stop
            doors_open_now();
            #ifdef BONUS_SOUND
                play_arrival_chime();
            #endif
        }
        else if (direction == IDLE && any_request_at(cf)) {   // parked, someone calls this floor
            doors_open_now();
            clear_request(cf);
        }
    }

    // --- hold refresh: only for calls going our way (or when idle) ---
    if (doors_open) {
        if (floor_request[cf]) { doors_hold(); floor_request[cf] = false; }
        if (up_request[cf]   && direction != MOVING_DOWN) { doors_hold(); up_request[cf] = false; }
        if (down_request[cf] && direction != MOVING_UP)   { doors_hold(); down_request[cf] = false; }
    }

    // --- auto-close ---
    if (doors_open && doors_hold_expired()) doors_close_now();
}

void update_fsm(void){
    static bool was_at_target = false;

    service_doors();                                   // decide the doors before we re-arm the edge

    bool at_target_now = (OCR1B == target_position);
    just_arrived = (at_target_now && !was_at_target);
    was_at_target = at_target_now;

    switch (current_state()) {

    case STATE_ARRIVING:
        // serve this stop and go no further, so the doors get to open before we retarget
        clear_request(current_floor());
        break;

    case STATE_DOORS_OPEN:
    case STATE_DWELL:
        break;

    case STATE_SCANNING:
        // SCAN rule: exhaust the current direction before reversing
        if (direction == MOVING_DOWN) {
            if (seek_next_stop(MOVING_DOWN)) break;
            if (seek_next_stop(MOVING_UP))   break;
        }
        else if (direction == MOVING_UP) {
            if (seek_next_stop(MOVING_UP))   break;
            if (seek_next_stop(MOVING_DOWN)) break;
        }
        else {   // IDLE - prefer picking people up over dropping off
            if (seek_next_stop(MOVING_UP))   break;
            if (seek_next_stop(MOVING_DOWN)) break;
        }
        if (at_target_now) direction = IDLE;   // parked with nothing pending anywhere
        break;
    }
}