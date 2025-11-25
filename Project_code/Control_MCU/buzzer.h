#ifndef BUZZER_H
#define BUZZER_H
#include <stdint.h>
void Buzzer_Init(void);
void Buzzer_On(uint32_t ms);
void Buzzer_Off(void);

#endif