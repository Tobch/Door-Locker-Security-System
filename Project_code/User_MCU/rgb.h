#ifndef RGB_H
#define RGB_H
#include <stdint.h>

#define RGB_RED   (1U<<1)   // PF1
#define RGB_BLUE  (1U<<2)   // PF2
#define RGB_GREEN (1U<<3)   // PF3

void RGB_Init(void);
void RGB_Set(uint8_t mask);   // OR of the three bits

#endif