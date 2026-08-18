#include "storage.h"
#include <avr/eeprom.h>

#define EEPROM_POSITION_ADDR 0

// read the last saved cabin position; caller decides what to do with out-of-range values
uint16_t load_position(void){
    return eeprom_read_word((uint16_t*)EEPROM_POSITION_ADDR);
}

// eeprom_update_word skips the physical write when the value is unchanged,
// which protects cell endurance (~100k writes) during long idle periods
void save_position(uint16_t position){
    eeprom_update_word((uint16_t*)EEPROM_POSITION_ADDR, position);
}