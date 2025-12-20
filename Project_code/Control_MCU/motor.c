#include "motor.h"
#include "utils.h"
#include "tm4c123gh6pm.h"
/* PWM on PB6 (M0PWM0) – 1 kHz, variable duty */
void Motor_Init(void) {
    GPIO_PORTB_AFSEL_R |= 0x40;
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0x0F000000) | 0x04000000;
    GPIO_PORTB_DEN_R |= 0x40;
  
    GPIO_PORTB_DIR_R |= 0x30; // PB4, PB5 as direction control
    GPIO_PORTB_DEN_R |= 0x30;
    SYSCTL_RCC_R |= (1<<20); // PWM clock divide
    SYSCTL_RCC_R = (SYSCTL_RCC_R & ~0x000E0000) | 0x000A0000; // /32 → 500 kHz
    PWM0_0_CTL_R = 0;
    PWM0_0_GENA_R = 0xC8;
    PWM0_0_LOAD_R = 499; // 1 kHz
    PWM0_0_CTL_R |= 1;
    PWM0_ENABLE_R |= 0x01;
    GPIO_PORTB_DATA_R &= ~0x30; // Start with motor stopped
}
/* 20 % duty → CW, 80 % duty → CCW */
void Motor_Unlock(void) {
    GPIO_PORTB_DATA_R = (GPIO_PORTB_DATA_R & ~0x30) | 0x10; // PB4=1, PB5=0
    PWM0_0_CMPA_R = 100; // 20 %
    Delay_ms(7000); // could be 5 to be faster
}
void Motor_Lock(void) {
    GPIO_PORTB_DATA_R = (GPIO_PORTB_DATA_R & ~0x30) | 0x20; // PB4=0, PB5=1
    PWM0_0_CMPA_R = 400; // 80 %
    Delay_ms(7000); // could be 5 to be faster
    PWM0_0_CMPA_R = 0; // REVISED: Set to 0 for full stop
    GPIO_PORTB_DATA_R &= ~0x30; // REVISED: Clear direction for safety
}