#ifndef UART_H
#define UART_H

#include <stdint.h>

void UART_Init(uint32_t baud);
void UART_SendByte(uint8_t data);
uint8_t UART_ReceiveByte(void);
void UART_SendString(const char *str);

#endif