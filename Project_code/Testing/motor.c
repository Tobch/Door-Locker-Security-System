#include <stdint.h>
#include "motor.h"
#include "tm4c123gh6pm.h"

void Motor_Init(void) {
    SYSCTL_RCGCGPIO_R |= (1U << 1);   // Port B
    SYSCTL_RCGCPWM_R  |= (1U << 0);   // PWM0
    volatile uint32_t delay = SYSCTL_RCGCGPIO_R;

    // Clock Divider /32
    SYSCTL_RCC_R |= (1<<20); 
    SYSCTL_RCC_R = (SYSCTL_RCC_R & ~0x000E0000) | 0x00080000;

    // PB6 (PWM)
    GPIO_PORTB_AFSEL_R |= 0x40;
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0x0F000000) | 0x04000000;
    GPIO_PORTB_DEN_R |= 0x40;
  
    // PB4, PB5 (Dir)
    GPIO_PORTB_DIR_R |= 0x30;
    GPIO_PORTB_DEN_R |= 0x30;
    GPIO_PORTB_DATA_R &= ~0x30;

    // PWM Generator
    PWM0_0_CTL_R = 0;
    PWM0_0_GENA_R = 0xC8;
    PWM0_0_LOAD_R = 499; // 1 kHz
    PWM0_0_CMPA_R = 0;
    PWM0_0_CTL_R |= 1;
    PWM0_ENABLE_R |= 0x01;
}

void Motor_Start(uint8_t direction) {
    if (direction == 1) { // Unlock
        GPIO_PORTB_DATA_R = (GPIO_PORTB_DATA_R & ~0x30) | 0x10; 
        PWM0_0_CMPA_R = 450; // 90% Duty
    } else if (direction == 2) { // Lock
        GPIO_PORTB_DATA_R = (GPIO_PORTB_DATA_R & ~0x30) | 0x20; 
        PWM0_0_CMPA_R = 450; 
    }
}

void Motor_Stop(void) {
    GPIO_PORTB_DATA_R &= ~0x30;
    PWM0_0_CMPA_R = 0;
}