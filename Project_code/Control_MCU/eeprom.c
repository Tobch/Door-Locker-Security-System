#include "eeprom.h"
#include "tm4c123gh6pm.h"

void EEPROM_Init(void) {
    SYSCTL_RCGCEEPROM_R |= 0x01;
    while (EEPROM_EEDONE_R & 0x01);
}
void EEPROM_Write(uint32_t addr, uint32_t data) {
    EEPROM_EEBLOCK_R = addr >> 4;
    EEPROM_EEOFFSET_R = addr & 0x0F;
    EEPROM_EERDWR_R = data;
    while (EEPROM_EEDONE_R & 0x01);
}
uint32_t EEPROM_Read(uint32_t addr) {
    EEPROM_EEBLOCK_R = addr >> 4;
    EEPROM_EEOFFSET_R = addr & 0x0F;
    return EEPROM_EERDWR_R;
}