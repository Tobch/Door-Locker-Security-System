#include "uart.h"
#include "tm4c123gh6pm.h"

void UART_Init(void) {
    // 1. Enable Clock for UART0 and Port A
    SYSCTL_RCGCUART_R |= (1U << 0); // UART0
    SYSCTL_RCGCGPIO_R |= (1U << 0); // Port A
    
    while ((SYSCTL_PRGPIO_R & (1U << 0)) == 0); 

    // 2. Configure PA0 (RX) and PA1 (TX)
    GPIO_PORTA_LOCK_R = 0x4C4F434B;
    GPIO_PORTA_CR_R   |= 0x03;
    GPIO_PORTA_AFSEL_R |= 0x03;     // Enable Alt Function on PA0, PA1
    GPIO_PORTA_PCTL_R  = (GPIO_PORTA_PCTL_R & ~0xFF) | 0x11; // UART0
    GPIO_PORTA_DEN_R   |= 0x03;     // Enable Digital
    GPIO_PORTA_AMSEL_R &= ~0x03;    // Disable Analog

    // 3. Configure UART0 (9600 baud, 8N1, 16MHz Clock)
    UART0_CTL_R &= ~0x01;           // Disable
    UART0_IBRD_R = 104;             // 16MHz/16/9600 = 104
    UART0_FBRD_R = 11;              
    UART0_LCRH_R = 0x70;            // 8-bit, no parity
    UART0_CC_R   = 0x0;             // System Clock
    UART0_CTL_R  |= 0x301;          // Enable UART, TX, RX
}

void UART_SendByte(uint8_t data) {
    while ((UART0_FR_R & 0x20) != 0); // Wait if TX Full
    UART0_DR_R = data;
}

uint8_t UART_ReceiveByte(void) {
    while ((UART0_FR_R & 0x10) != 0); // Wait if RX Empty
    return (uint8_t)(UART0_DR_R & 0xFF);
}

void UART_SendString(const char *str) {
    while (*str) {
        UART_SendByte(*str++);
    }
}