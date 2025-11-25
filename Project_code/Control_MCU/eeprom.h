#ifndef EEPROM_H
#define EEPROM_H
#include <stdint.h>
void EEPROM_Init(void);
void EEPROM_Write(uint32_t addr, uint32_t data);
uint32_t EEPROM_Read(uint32_t addr);

#endif