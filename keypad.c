#include "keypad.h"
#include "tick.h"
#include <avr/io.h>

#define DEBOUNCE_MS 20   // how long a reading must hold still before we trust it

static uint8_t row_bit[4]     = { PG0,    PL3,    PL4,    PL6    };
static uint8_t col_bit[3]     = { PL7,    PG1,    PL5            };

static char keymap[4][3] = {
    {'1','2','3'},
    {'4','5','6'},
    {'7','8','9'},
    {'*','0','#'}
};

void keypad_init(void){
    DDRG |= (1<<row_bit[0]);            // Row1, Row2 as outputs
    PORTG |= (1<<row_bit[0]);           // Row1, Row2 HIGH

    DDRL |=  (1<<row_bit[1]) | (1<<row_bit[2]) | (1<<row_bit[3]);            // Row3, Row4 as outputs
    PORTL |= (1<<row_bit[1]) | (1<<row_bit[2]) | (1<<row_bit[3]);           // Row3, Row4 HIGH

    // Columns: inputs, with pull-ups enabled

    DDRG &= ~(1<<col_bit[1]);
    PORTG |= (1<<col_bit[1]);     // Col2 as input with pull-up
    DDRL &= ~((1<<col_bit[0]) | (1<<col_bit[2]));   // Col1-3 as inputs
    PORTL |= (1<<col_bit[0]) | (1<<col_bit[2]);     // enable their pull-ups
}

static char scan_keypad(void){
    // ensure all rows start HIGH before testing any of them
    PORTG |= (1<<row_bit[0]);
    PORTL |= (1<<row_bit[1]) | (1<<row_bit[2]) | (1<<row_bit[3]);

    // --- Row 1 (PG0) ---
    PORTG &= ~(1<<row_bit[0]);       // drive row 1 LOW, rows 1-3 stay HIGH
    if(!(PINL & (1<<col_bit[0]))){ PORTG |= (1<<row_bit[0]); return keymap[0][0]; }
    if(!(PING & (1<<col_bit[1]))){ PORTG |= (1<<row_bit[0]); return keymap[0][1]; }
    if(!(PINL & (1<<col_bit[2]))){ PORTG |= (1<<row_bit[0]); return keymap[0][2]; }
    PORTG |= (1<<row_bit[0]);        // drive row 1 HIGH again

    // --- Row 2 (PG1) ---
    PORTL &= ~(1<<row_bit[1]);       // drive row 2 LOW
    if(!(PINL & (1<<col_bit[0]))){ PORTL |= (1<<row_bit[1]); return keymap[1][0]; }
    if(!(PING & (1<<col_bit[1]))){ PORTL |= (1<<row_bit[1]); return keymap[1][1]; }
    if(!(PINL & (1<<col_bit[2]))){ PORTL |= (1<<row_bit[1]); return keymap[1][2]; }
    PORTL |= (1<<row_bit[1]);        // drive row 2 HIGH again

    // --- Row 3 (PL3) ---
    PORTL &= ~(1<<row_bit[2]);       // drive row 3 LOW
    if(!(PINL & (1<<col_bit[0]))){ PORTL |= (1<<row_bit[2]); return keymap[2][0]; }
    if(!(PING & (1<<col_bit[1]))){ PORTL |= (1<<row_bit[2]); return keymap[2][1]; }
    if(!(PINL & (1<<col_bit[2]))){ PORTL |= (1<<row_bit[2]); return keymap[2][2]; }
    PORTL |= (1<<row_bit[2]);        // drive row 3 HIGH again 

    // --- Row 4 (PL6) ---
    PORTL &= ~(1<<row_bit[3]);       // drive row 4 LOW
    if(!(PINL & (1<<col_bit[0]))){ PORTL |= (1<<row_bit[3]); return keymap[3][0]; }
    if(!(PING & (1<<col_bit[1]))){ PORTL |= (1<<row_bit[3]); return keymap[3][1]; }
    if(!(PINL & (1<<col_bit[2]))){ PORTL |= (1<<row_bit[3]); return keymap[3][2]; }
    PORTL |= (1<<row_bit[3]);        // drive row 4 HIGH again

    return 0; // no key pressed
}

char read_key(void){
    static char previous_key      = 0;   // what scan_keypad() returned last time we checked
    static char last_confirmed_key     = 0;   // the last value that passed debounce and was returned
    static uint32_t key_changed_at = 0;  // the tick at which current_key last changed

    char current_key = scan_keypad();

    // check if it changed since last time we checked
    if (current_key != previous_key) { 
        previous_key = current_key;  
        key_changed_at = ticks;  
    }

    // has the reading held still long enough to trust?
    if (ticks - key_changed_at >= DEBOUNCE_MS) {
        // is it newkey different from the last confirmed key? If so, return it to the caller
        if (current_key != last_confirmed_key) {
            last_confirmed_key = current_key;   
            return last_confirmed_key; 
        }
    }

    return 0;   // either still bouncing, or nothing new since last time
}