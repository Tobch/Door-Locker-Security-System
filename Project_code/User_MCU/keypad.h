#ifndef KEYPAD_H
#define KEYPAD_H
#include <stdint.h>
#include <stdbool.h>

void Keypad_Init(void);
uint8_t Keypad_GetKey(void);
#endif
 