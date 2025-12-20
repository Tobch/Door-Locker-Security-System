#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    EEPROM_OK = 0,
    EEPROM_ERROR,
    EEPROM_BUSY,
    EEPROM_WRITE_PROTECTED
} EEPROM_Status_t;

void EEPROM_Init(void);
EEPROM_Status_t EEPROM_Write(uint32_t addr, uint32_t data);
EEPROM_Status_t EEPROM_Read(uint32_t addr, uint32_t *data);
bool EEPROM_IsReady(void);

#endif