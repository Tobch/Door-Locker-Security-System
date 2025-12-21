#include "utils.h"
#include "tm4c123gh6pm.h"
#include <stdint.h>

void Delay_Init(void) {
    // Disable SysTick during setup
    NVIC_ST_CTRL_R = 0;
    
    // Set maximum reload value
    NVIC_ST_RELOAD_R = 0x00FFFFFF;
    
    // Clear current value
    NVIC_ST_CURRENT_R = 0;
    
    // Enable SysTick with core clock
    NVIC_ST_CTRL_R = 0x05;  // Enable, use core clock, no interrupt
}

void Delay_us(uint32_t us) {
    // Calculate ticks needed (16 MHz clock = 16 ticks per microsecond)
    uint32_t ticks = us * 16;
    
    // Set reload value
    NVIC_ST_RELOAD_R = ticks - 1;
    
    // Clear current value
    NVIC_ST_CURRENT_R = 0;
    
    // Wait for count flag
    while ((NVIC_ST_CTRL_R & 0x00010000) == 0);
}

void Delay_ms(uint32_t ms) {
    for (uint32_t i = 0; i < ms; ++i) {
        Delay_us(1000);
    }
}
