#include "uart.h"
#include "uart_protocol.h"
#include "tm4c123gh6pm.h"

#define SYSCLK_FREQ  16000000UL     // Default PIOSC = 16 MHz (safe, no PLL needed)

void UART_Init(uint32_t baud)
{
    SYSCTL_RCGCUART_R |= 0x01;     // Enable UART0 clock
    SYSCTL_RCGCGPIO_R |= 0x01;     // Enable PORTA clock
    while ((SYSCTL_PRGPIO_R & 0x01) == 0);  // Wait for GPIO ready

    UART0_CTL_R = 0;               // Disable UART during config

    // Baud rate calculation (16 MHz / 16 = 1M clock → exact for 9600, 115200, etc.)
    uint32_t brd = SYSCLK_FREQ / (16 * baud);
    UART0_IBRD_R = brd;
    UART0_FBRD_R = ((SYSCLK_FREQ * 4 / baud) - brd * 64 + 32) / 64;

    UART0_LCRH_R = 0x70;           // 8-bit, FIFO enabled, no parity, 1 stop bit
    UART0_CC_R   = 0x0;            // Use system clock
    UART0_CTL_R  = 0x301;          // Enable UART, TXE, RXE

    // PA0 = RX, PA1 = TX
    GPIO_PORTA_AFSEL_R |= 0x03;
    GPIO_PORTA_PCTL_R  = (GPIO_PORTA_PCTL_R & 0xFFFFFF00) | 0x11;
    GPIO_PORTA_DEN_R   |= 0x03;
    GPIO_PORTA_DEN_R   |= 0x03;    // Digital enable
    GPIO_PORTA_AMSEL_R &= ~0x03;   // Disable analog
}

void UART_SendByte(uint8_t data)
{
    while (UART0_FR_R & (1<<5));   // Wait until TX FIFO not full
    UART0_DR_R = data;
}

uint8_t UART_ReceiveByte(void)
{
    while (UART0_FR_R & (1<<4));   // Wait until RX FIFO not empty
    return (uint8_t)UART0_DR_R;
}

void UART_SendString(const char *str)
{
    while (*str) UART_SendByte(*str++);
}

/* ======================= Protocol Functions (same in both MCUs) ======================= */
void Send_CheckPassword(const char* pw)
{
    UART_SendByte(CMD_CHK_PASS);
    for (int i = 0; i < 5; i++) UART_SendByte(pw[i] - '0');  // Send digits as binary 0-9
    UART_SendByte(EOT);
}

void Send_SetPassword(const char* pw)
{
    UART_SendByte(CMD_SET_PASS);
    for (int i = 0; i < 5; i++) UART_SendByte(pw[i] - '0');
    UART_SendByte(EOT);
}

void Send_SaveTimeout(uint8_t sec)
{
    UART_SendByte(CMD_SAVE_TIMEOUT);
    UART_SendByte(sec);
    UART_SendByte(EOT);
}

void Send_Unlock(void)      { UART_SendByte(CMD_OPEN_DOOR); UART_SendByte(EOT); }
void Send_Lockout(void)     { UART_SendByte(CMD_LOCKOUT);   UART_SendByte(EOT); }
void Send_WrongPass(uint8_t attempt) { UART_SendByte(CMD_WRONG_PASS); UART_SendByte(attempt); UART_SendByte(EOT); }
void Send_OK(void)          { UART_SendByte(CMD_OK);        UART_SendByte(EOT); }
void Send_Error(void)       { UART_SendByte(CMD_ERROR);     UART_SendByte(EOT); }