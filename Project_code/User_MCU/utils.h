#ifndef UTILS_H
#define UTILS_H

#include <stdint.h>
#include "tm4c123gh6pm.h"

#define SYSCLK_FREQ   16000000UL   // 16 MHz (default PLL off)

/* Simple busy-wait delays (SysTick) */

static inline void Delay_Init(void) {
    NVIC_ST_CTRL_R = 0;
    NVIC_ST_RELOAD_R = 0x00FFFFFF;
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x05;               // enable, core clock
}

static inline void Delay_us(uint32_t us) {
    NVIC_ST_RELOAD_R = us * (SYSCLK_FREQ/1000000UL) - 1;
    NVIC_ST_CURRENT_R = 0;
    while ((NVIC_ST_CTRL_R & (1U<<16)) == 0);
}

static inline void Delay_ms(uint32_t ms) {
    for (uint32_t i = 0; i < ms; ++i) Delay_us(1000);
}

#endif /* UTILS_H */
