#ifndef LCD_H
#define LCD_H
#include <stdint.h>

#define RS   (1U<<0)      // PD0
#define EN   (1U<<1)      // PD1
#define DATA_MASK 0x3C    // PD2-PD3, PE0-E1 (D4-D7)

void LCD_Init(void);
void LCD_Clear(void);
void LCD_Print(const char *s);
void LCD_Command(uint8_t cmd);
void LCD_Data(uint8_t data);
#endif