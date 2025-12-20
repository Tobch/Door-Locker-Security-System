#ifndef UTILS_H
#define UTILS_H
#include <stdint.h>
#include "tm4c123gh6pm.h"

#define SYSCLK_FREQ   16000000UL    

void Delay_Init(void);
void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);
#endif
