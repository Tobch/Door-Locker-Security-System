#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>
void Timer_Init(void);
void Timer_DelaySec(uint8_t sec);   // blocking, uses Timer0

#endif