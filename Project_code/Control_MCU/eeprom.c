#include "eeprom.h"
#include "tm4c123gh6pm.h"
#include "utils.h"
#include <stddef.h>

void EEPROM_Init(void) {
    SYSCTL_RCGCEEPROM_R |= 0x01;
    
    // Wait for EEPROM to be ready
    while (EEPROM_EEDONE_R & 0x01);
    Delay_ms(10);  // Additional wait per datasheet
}

bool EEPROM_IsReady(void) {
    return ((EEPROM_EEDONE_R & 0x01) == 0);
}

EEPROM_Status_t EEPROM_Write(uint32_t addr, uint32_t data) {
    if (!EEPROM_IsReady()) {
        return EEPROM_BUSY;
    }
    
    // Valid address check (0-2047 for TM4C123)
    if (addr > 2047) {
        return EEPROM_ERROR;
    }
    
    EEPROM_EEBLOCK_R = addr >> 4;
    EEPROM_EEOFFSET_R = addr & 0x0F;
    EEPROM_EERDWR_R = data;
    
    while (!EEPROM_IsReady());  // Wait for completion
    
    // Check for errors
    if (EEPROM_EESUPP_R & (1<<3)) {  // PRETRY error
        EEPROM_EESUPP_R |= (1<<3);
        return EEPROM_ERROR;
    }
    
    return EEPROM_OK;
}

EEPROM_Status_t EEPROM_Read(uint32_t addr, uint32_t *data) {
    if (!EEPROM_IsReady()) {
        return EEPROM_BUSY;
    }
    
    if (addr > 2047 || data == NULL) {
        return EEPROM_ERROR;
    }
    
    EEPROM_EEBLOCK_R = addr >> 4;
    EEPROM_EEOFFSET_R = addr & 0x0F;
    *data = EEPROM_EERDWR_R;
    
    return EEPROM_OK;
}