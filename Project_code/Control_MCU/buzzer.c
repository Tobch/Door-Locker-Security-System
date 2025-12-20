#include "buzzer.h"
#include "utils.h"
#include "tm4c123gh6pm.h"
void Buzzer_Init(void) {
    GPIO_PORTB_AFSEL_R |= 0x80; // PB7 = M0PWM1
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0xF0000000) | 0x40000000;
    GPIO_PORTB_DEN_R |= 0x80;
    PWM0_1_CTL_R = 0;
    PWM0_1_GENA_R = 0xC8;
    PWM0_1_LOAD_R = 3999; // 4 kHz tone
    PWM0_1_CMPA_R = 2000; // 50 %
    PWM0_1_CTL_R |= 1;
    PWM0_ENABLE_R |= 0x02;
}
// REVISED: Removed delay from On, added Beep for short sounds
void Buzzer_On(void) {
    PWM0_1_CTL_R |= 1;
}
void Buzzer_Off(void) { PWM0_1_CTL_R &= ~1; }
void Buzzer_Beep(uint32_t ms) {
    Buzzer_On();
    Delay_ms(ms);
    Buzzer_Off();
}