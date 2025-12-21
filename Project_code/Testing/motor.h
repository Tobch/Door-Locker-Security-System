#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

void Motor_Init(void);
void Motor_Start(uint8_t direction); // 1=Unlock, 2=Lock
void Motor_Stop(void);

#endif
