#include "lcd.h"
#include "utils.h"
#include "tm4c123gh6pm.h"

#define RS (1U<<0)  // PD0
#define EN (1U<<1)  // PD1

static void LCD_Write4(uint8_t nibble)
{
    // Clear data bits only (PD2,PD3,PE0,PE1)
    GPIO_PORTD_DATA_R &= ~(0x0C);  // Clear PD2, PD3
    GPIO_PORTE_DATA_R &= ~(0x03);  // Clear PE0, PE1

    // Set data bits
    if (nibble & 0x1) GPIO_PORTD_DATA_R |= (1<<2);   // D4 -> PD2
    if (nibble & 0x2) GPIO_PORTD_DATA_R |= (1<<3);   // D5 -> PD3
    if (nibble & 0x4) GPIO_PORTE_DATA_R |= (1<<0);   // D6 -> PE0
    if (nibble & 0x8) GPIO_PORTE_DATA_R |= (1<<1);   // D7 -> PE1
}

static void pulse(void)
{
    GPIO_PORTD_DATA_R |= EN;      // Set E pin only (PD1)
    Delay_us(1);
    GPIO_PORTD_DATA_R &= ~EN;     // Clear E pin only (PD1)
    Delay_us(1);
}

void LCD_Command(uint8_t cmd)
{
    GPIO_PORTD_DATA_R &= ~RS;     // RS = 0 (command)

    LCD_Write4(cmd >> 4);         // High nibble
    pulse();
    LCD_Write4(cmd & 0x0F);       // Low nibble  
    pulse();

    if(cmd == 0x01) Delay_ms(2);  // Clear command needs more time
    else Delay_us(50);
}

void LCD_Data(uint8_t data)
{
    GPIO_PORTD_DATA_R |= RS;      // RS = 1 (data)

    LCD_Write4(data >> 4);        // High nibble
    pulse();
    LCD_Write4(data & 0x0F);      // Low nibble
    pulse();

    Delay_us(50);
}

void LCD_Init(void)
{
    // PD0(RS), PD1(E), PD2(D4), PD3(D5) as outputs
    GPIO_PORTD_DIR_R |= 0x0F;
    GPIO_PORTD_DEN_R |= 0x0F;

    // PE0(D6), PE1(D7) as outputs  
    GPIO_PORTE_DIR_R |= 0x03;
    GPIO_PORTE_DEN_R |= 0x03;

    Delay_ms(20);

    // Initialization sequence
    LCD_Command(0x33);
    LCD_Command(0x32);
    LCD_Command(0x28); // 4-bit, 2-line
    LCD_Command(0x0C); // Display on, cursor off
    LCD_Command(0x06); // Entry mode
    LCD_Command(0x01); // Clear
    Delay_ms(2);
}

void LCD_Clear(void) {
    LCD_Command(0x01);
    Delay_ms(2);
}

void LCD_Print(const char *s) {
    while (*s) LCD_Data(*s++);
}