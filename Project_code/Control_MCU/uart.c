#include "uart.h"
#include "uart_protocol.h"
#include "tm4c123gh6pm.h"

#define SYSCLK_FREQ  16000000UL

void UART_Init(uint32_t baud)
{   
    /* Enable UART2 and GPIO Port D clocks */
    SYSCTL_RCGCUART_R |= 0x04;       // Enable UART2 clock
    SYSCTL_RCGCGPIO_R |= 0x08;       // Enable PORTD clock
    while ((SYSCTL_PRGPIO_R & 0x08) == 0); // Wait for GPIOD ready

    /* Disable UART during configuration */
    UART2_CTL_R = 0;
    
    /* Configure baud rate */
    uint32_t brd = SYSCLK_FREQ / (16 * baud);
    UART2_IBRD_R = brd;
    UART2_FBRD_R = ((SYSCLK_FREQ * 4 / baud) - brd * 64 + 32) / 64;

    /* Configure UART frame format */
    UART2_LCRH_R = 0x70;             // 8-bit, FIFO enabled, no parity, 1 stop bit
    UART2_CC_R   = 0x0;              // Use system clock
    UART2_CTL_R  = 0x301;            // Enable UART, TXE, RXE

    /* Configure GPIO pins PD6 (U2Rx) and PD7 (U2Tx) for UART */
    GPIO_PORTD_AFSEL_R |= 0xC0;      // Enable alternate function on PD6-7
    GPIO_PORTD_PCTL_R  = (GPIO_PORTD_PCTL_R & 0x00FFFFFF) | 0x11000000; // UART2
    GPIO_PORTD_DEN_R   |= 0xC0;      // Digital enable PD6/PD7
    GPIO_PORTD_AMSEL_R &= ~0xC0;     // Disable analog
}

void UART_SendByte(uint8_t data)
{
    /* Wait until TX FIFO has space */
    while (UART2_FR_R & (1<<5));     // TXFF bit (FIFO full)
    UART2_DR_R = data;
}

uint8_t UART_ReceiveByte(void)
{
    /* Wait until RX FIFO has data */
    while (UART2_FR_R & (1<<4));     // RXFE bit (FIFO empty)
    return (uint8_t)UART2_DR_R;
}

void UART_SendString(const char *str)
{
    while (*str) {
        UART_SendByte(*str++);
    }
}

/* ======================= Protocol Functions ======================= */

/* Control → HMI commands */
void Send_Unlock(void)
{
    UART_SendByte(CMD_OPEN_DOOR);
    UART_SendByte(EOT);
}

void Send_Lockout(void)
{
    UART_SendByte(CMD_LOCKOUT);
    UART_SendByte(EOT);
}

void Send_WrongPass(uint8_t attempt)
{
    if (attempt > 3) attempt = 3;  // Sanity check
    
    UART_SendByte(CMD_WRONG_PASS);
    UART_SendByte(attempt);
    UART_SendByte(EOT);
}

void Send_OK(void)
{
    UART_SendByte(CMD_OK);
    UART_SendByte(EOT);
}

void Send_Error(void)
{
    UART_SendByte(CMD_ERROR);
    UART_SendByte(EOT);
}