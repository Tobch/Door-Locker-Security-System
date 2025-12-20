/* uart_protocol.h - Shared between User_MCU and Control_MCU */
#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include <stdint.h>

/* Command IDs */
#define CMD_SET_PASS        0x01  // H→C: Set initial password
#define CMD_CHK_PASS        0x02  // H→C: Check password
#define CMD_OPEN_DOOR       0x03  // C→H: Door unlocked
#define CMD_SAVE_TIMEOUT    0x04  // H→C: Save timeout value
#define CMD_LOCKOUT         0x05  // C→H: Enter lockout
#define CMD_WRONG_PASS      0x06  // C→H: Wrong password (attempt X/3)
#define CMD_OK              0x07  // C→H: Operation success
#define CMD_ERROR           0x08  // C→H: General error 
#define EOT                 0xFF  // End of Transmission

/* User → Control */
void Send_CheckPassword(const char* pw);        // 5 digits
void Send_SetPassword(const char* pw);          // Initial setup
void Send_SaveTimeout(uint8_t seconds);         // 5–30
 

/* Control → User */
void Send_Unlock(void);
void Send_Lockout(void);
void Send_WrongPass(uint8_t attempt);
void Send_OK(void);
void Send_Error(void);

#endif