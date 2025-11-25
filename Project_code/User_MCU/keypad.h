#ifndef KEYPAD_H
#define KEYPAD_H
#include <stdint.h>

void Keypad_Init(void);
uint8_t Keypad_GetKey(void);   // returns 0-9, 'A'-'D', '*' , '#' or 0xFF

#endif