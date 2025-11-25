#include "keypad.h"
#include "utils.h"
#include "tm4c123gh6pm.h"

static const uint8_t map[4][4] = {
    {'1','2','3','A'}, 
    {'4','5','6','B'},
    {'7','8','9','C'}, 
    {'*','0','#','D'}
};

void Keypad_Init(void) {
    // ---- ROWS PA4–PA7 (output) ----
    GPIO_PORTA_DIR_R |= 0xF0;
    GPIO_PORTA_DEN_R |= 0xF0;
    GPIO_PORTA_AFSEL_R &= ~0xF0;
    GPIO_PORTA_AMSEL_R &= ~0xF0;

    // ---- COLUMNS PB0–PB3 (input + pull-up) ----
    GPIO_PORTB_DIR_R &= ~0x0F;
    GPIO_PORTB_DEN_R |= 0x0F;
    GPIO_PORTB_PUR_R |= 0x0F;
    GPIO_PORTB_AFSEL_R &= ~0x0F;
    GPIO_PORTB_AMSEL_R &= ~0x0F;
}

uint8_t Keypad_GetKey(void) {
    for (uint8_t row = 0; row < 4; row++) {

        // Drive all rows HIGH
        GPIO_PORTA_DATA_R |= 0xF0;

        // Drive only this row LOW (active low)
        GPIO_PORTA_DATA_R &= ~(1U << (row + 4));

        Delay_us(5);

        // Check every column PB0–PB3
        for (uint8_t col = 0; col < 4; col++) {
            if ((GPIO_PORTB_DATA_R & (1U << col)) == 0) {

                Delay_ms(20);  // debounce

                // Wait until key released
                while ((GPIO_PORTB_DATA_R & (1U << col)) == 0);

                return map[row][col];
            }
        }
    }

    return 0xFF; // nothing pressed
}