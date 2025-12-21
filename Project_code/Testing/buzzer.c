/* buzzer.c - LOUDER Version */
#include "buzzer.h"
#include "tm4c123gh6pm.h"
#include "utils.h" 

void Buzzer_Init(void) {
    SYSCTL_RCGCGPIO_R |= (1U << 1); // Enable Port B
    volatile uint32_t delay = SYSCTL_RCGCGPIO_R;
    
    // 1. Configure Pin Direction and Digital Enable
    GPIO_PORTB_DIR_R |= 0x80;       // PB7 Output
    GPIO_PORTB_DEN_R |= 0x80;       // Digital Enable
    
    // 2. ENABLE HIGH CURRENT DRIVE (Crucial for loudness)
    // This allows the pin to supply up to 8mA instead of the default 2mA
    GPIO_PORTB_DR8R_R |= 0x80;      

    GPIO_PORTB_DATA_R &= ~0x80;     // Start Off
}

void Buzzer_On(void) {
    // Generate a 2.5kHz Tone (Resonant frequency for most buzzers)
    // 200us High + 200us Low = 400us Period = 2500Hz
    
    // Loop count increased to 1000 to keep the beep duration roughly the same (0.4s)
    for (int i = 0; i < 1000; i++) {
        GPIO_PORTB_DATA_R |= 0x80;  // High
        Delay_us(200);              // Wait 200 microseconds
        GPIO_PORTB_DATA_R &= ~0x80; // Low
        Delay_us(200);              // Wait 200 microseconds
    }
}

void Buzzer_Off(void) {
    GPIO_PORTB_DATA_R &= ~0x80;     // Ensure Off
}