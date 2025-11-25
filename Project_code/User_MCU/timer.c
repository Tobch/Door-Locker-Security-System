#include "timer.h"
#include "utils.h"
#include "tm4c123gh6pm.h"

void Timer_Init(void) {
    SYSCTL_RCGCTIMER_R |= 0x01;
    TIMER0_CTL_R = 0;
    TIMER0_CFG_R = 0;               // 32-bit mode
    TIMER0_TAMR_R = 0x02;           // periodic
}
void Timer_DelaySec(uint8_t sec) {
    TIMER0_TAILR_R = SYSCLK_FREQ;
    TIMER0_CTL_R |= 0x01;
    for (uint8_t i = 0; i < sec; ++i) {
        while ((TIMER0_RIS_R & 0x01) == 0);
        TIMER0_ICR_R = 0x01;
    }
    TIMER0_CTL_R &= ~0x01;
}