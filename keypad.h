#ifndef KEYPAD_H
#define KEYPAD_H
void keypad_init(void);
char read_key(void);   // debounced; scanning itself is private to keypad.c
#endif