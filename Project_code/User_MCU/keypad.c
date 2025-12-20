#include "keypad.h"
#include "utils.h"
#include "tm4c123gh6pm.h"
// ==================== GLOBAL VARIABLES ====================
// Key mapping
static const uint8_t keymap[4][4] = {
    {'1', '2', '3', 'A'}, // Row 0
    {'4', '5', '6', 'B'}, // Row 1
    {'7', '8', '9', 'C'}, // Row 2
    {'*', '0', '#', 'D'} // Row 3
};
// ==================== KEYPAD INITIALIZATION ====================
void Keypad_Init(void) {
    // ---- ROWS PA4–PA7 (output, initially all HIGH) ----
    GPIO_PORTA_DIR_R |= 0xF0; // PA4-PA7 as outputs
    GPIO_PORTA_DEN_R |= 0xF0; // Digital enable
    GPIO_PORTA_AFSEL_R &= ~0xF0; // Disable alternate function
    GPIO_PORTA_AMSEL_R &= ~0xF0; // Disable analog
    GPIO_PORTA_DATA_R |= 0xF0; // All rows HIGH (inactive)
    // ---- COLUMNS PB0–PB3 (input + pull-up) ----
    GPIO_PORTB_DIR_R &= ~0x0F; // PB0-PB3 as inputs
    GPIO_PORTB_DEN_R |= 0x0F; // Digital enable
    GPIO_PORTB_PUR_R |= 0x0F; // Enable pull-up resistors
    GPIO_PORTB_AFSEL_R &= ~0x0F; // Disable alternate function
    GPIO_PORTB_AMSEL_R &= ~0x0F; // Disable analog
}
// ==================== KEY SCANNING FUNCTION ====================
uint8_t Keypad_GetKey(void)
{
    for (uint8_t row = 0; row < 4; row++) {
        GPIO_PORTA_DATA_R |= 0xF0; // all rows HIGH
        GPIO_PORTA_DATA_R &= ~(1U << (row + 4)); // current row LOW
        Delay_us(5);
        uint8_t cols = (~GPIO_PORTB_DATA_R) & 0x0F;
        if (cols) {
            for (uint8_t col = 0; col < 4; col++) {
                if (cols & (1 << col)) {
                    while ((~GPIO_PORTB_DATA_R) & (1 << col));
                    GPIO_PORTA_DATA_R |= 0xF0;
                    return keymap[row][col];
                }
            }
        }
    }
    GPIO_PORTA_DATA_R |= 0xF0;
    return 0xFF;
}