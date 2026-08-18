#include "buzzer.h"

#ifdef BONUS_SOUND

#include "fsm.h"
#include "tick.h"
#include <avr/io.h>

// OCR2A values for a few notes
#define NOTE_C4 118
#define NOTE_E4  94
#define NOTE_G4  79
#define NOTE_C5  59

#define NOTE_DURATION_MS 150

static bool chime_pending = false;
static uint8_t melody[4];          // notes for the current chime
static uint8_t note_index = 0;
static uint32_t note_started_at = 0;

void buzzer_init(void){
    DDRB |= (1 << PB4);            // OC2A output
    TCCR2A = (1 << WGM21);         // CTC mode
    TCCR2B = (1 << CS22) | (1 << CS21);    // Set prescaler to 256
}

static void play_note(uint8_t ocr_value){
    OCR2A = ocr_value;
    TCCR2A |= (1 << COM2A0);               // toggle OC2A on compare match — generates the square wave
}

static void silence(void){
    TCCR2A &= ~(1 << COM2A0);      // disconnect the pin from the timer
}

// queue up a 4-note chime — ascending if we arrived going up, descending if down
void play_arrival_chime(void){
    chime_pending = true;
    
    if (direction == MOVING_DOWN) {
        melody[0] = NOTE_C5; melody[1] = NOTE_G4; melody[2] = NOTE_E4; melody[3] = NOTE_C4;
    } else {
        melody[0] = NOTE_C4; melody[1] = NOTE_E4; melody[2] = NOTE_G4; melody[3] = NOTE_C5;
    }
}

void update_buzzer(void){
    if (!chime_pending) return;                    // no chime queued

    if (ticks - note_started_at < NOTE_DURATION_MS) return;

    if (note_index >= 4) {                              // chime finished
        chime_pending = false;
        note_index = 0;
        note_started_at = 0;
        silence();
        return;
    } else {
        play_note(melody[note_index]);
        note_started_at = ticks;
        note_index++;
    }
}

#endif
