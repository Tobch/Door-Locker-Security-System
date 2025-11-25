#include "adc.h"
#include "tm4c123gh6pm.h"

void ADC_Init(void) {
    /* PE4 = AIN9 */
    GPIO_PORTE_AFSEL_R |= 0x10;
    GPIO_PORTE_DEN_R   &= ~0x10; 
    GPIO_PORTE_AMSEL_R |= 0x10;

    ADC0_ACTSS_R &= ~0x08;          // disable SS3
    ADC0_EMUX_R  &= ~0xF000;
    ADC0_SSMUX3_R = 9;              // AIN9
    ADC0_SSCTL3_R = 0x06;           // end, IE
    ADC0_ACTSS_R  |= 0x08;          // enable SS3
}

uint16_t ADC_Read(void) {
    ADC0_PSSI_R = 0x08;
    while ((ADC0_RIS_R & 0x08) == 0);
    ADC0_ISC_R = 0x08;
    return ADC0_SSFIFO3_R & 0xFFF;
}