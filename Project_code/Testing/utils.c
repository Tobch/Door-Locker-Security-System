/* utils.c - Fixed to include Delay_us */
#include "utils.h"
#include <stdint.h>

// Approx 1ms delay at 16MHz
void Delay_ms(uint32_t ms) {
    uint32_t i, j;
    for (i = 0; i < ms; i++) {
        for (j = 0; j < 3180; j++) {} 
    }
}

// Approx 1us delay at 16MHz
void Delay_us(uint32_t us) {
    uint32_t i, j;
    for (i = 0; i < us; i++) {
        for (j = 0; j < 3; j++) {} // Short loop for microseconds
    }
}