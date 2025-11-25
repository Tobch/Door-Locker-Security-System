#include "rgb.h"
#include "tm4c123gh6pm.h"

void RGB_Init(void) {
    GPIO_PORTF_DIR_R |= 0x0E;
    GPIO_PORTF_DEN_R |= 0x0E;
}
void RGB_Set(uint8_t mask) {
    GPIO_PORTF_DATA_R = (GPIO_PORTF_DATA_R & ~0x0E) | (mask << 1);
}