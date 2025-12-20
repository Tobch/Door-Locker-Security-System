#include "tm4c123gh6pm.h"
#include <stdint.h>
#include <stdbool.h>
#include "uart.h"
#include "uart_protocol.h"
#include "timer.h"
#include "motor.h"
#include "buzzer.h"
#include "eeprom.h"
// ==================== EEPROM Addresses ====================
#define PASS_ADDR 0x000
#define PASS_CHECKSUM 0x005 // Checksum byte
#define TIMEOUT_ADDR 0x008
#define LOCKOUT_TIME_ADDR 0x00C
// ==================== Global Variables ====================
uint8_t saved_password[5] = {1,2,3,4,5}; // Default password
uint8_t timeout_sec = 15; // Default 15 sec
uint8_t wrong_attempts = 0;
bool system_ready = false;
static volatile bool lockout_active = false;
// REVISED: Added busy flag for door operations
static volatile bool door_busy = false;
void Start_Lockout(void) {
    lockout_active = true;
    Buzzer_On(); // REVISED: Continuous alarm
    Delay_ms(60000); // 60 sec lockout
    Buzzer_Off();
    lockout_active = false;
}
// ==================== Function Prototypes ====================
void System_Init(void);
void Load_Config_From_EEPROM(void);
void Save_Password_To_EEPROM(const uint8_t* pw);
void Save_Timeout_To_EEPROM(uint8_t sec);
bool Compare_Password(const uint8_t* entered);
void Process_Command(void);
// ==================== UART RX Buffer ====================
#define RX_BUF_SIZE 10
static uint8_t rx_buffer[RX_BUF_SIZE];
static uint8_t rx_index = 0;
// ==================== UART0 Interrupt Handler ====================
void UART3_Handler(void)
{
    uint8_t byte = UART_ReceiveByte();
    if (byte == EOT) // End of transmission
    {
        if (rx_index > 0)
            Process_Command();
        rx_index = 0;
    }
    else if (rx_index < RX_BUF_SIZE - 1)
    {
        rx_buffer[rx_index++] = byte;
    }
    UART3_ICR_R = 0x10; // Clear RX interrupt
}
// ==================== Main ====================
int main(void)
{
    System_Init();
    Load_Config_From_EEPROM();
    system_ready = true;
    while (1)
    {
        // Everything is interrupt-driven – just wait
        __asm(" WFI"); // Wait For Interrupt
    }
}
// ==================== Initialization ====================
void System_Init(void)
{
    SYSCTL_RCGCPWM_R |= 0x01;
    // Clock = 16 MHz (default)
    UART_Init(9600); // or 115200
    Timer_Init(); // For delays
    Motor_Init();
    Buzzer_Init();
    Delay_Init();
    EEPROM_Init(); // REVISED: Added here to enable EEPROM clock
    // Enable UART0 interrupt
    UART3_IM_R |= 0x10; // RX interrupt mask
    // NVIC_ST_CTRL_R |= 0x02;
    NVIC_EN1_R |= (1 << 27); // Enable UART3 interrupt (IRQ23)
    __asm(" CPSIE I"); // Global interrupt enable, __asm() used to embedd assembly
}
static uint8_t Calculate_Checksum(const uint8_t *data, uint8_t len) {
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len; i++) {
        checksum ^= data[i];
        checksum += 17; // Simple obfuscation
    }
    return checksum;
}
// ==================== Load/Save EEPROM ====================
void Load_Config_From_EEPROM(void) {
    uint32_t temp;
    uint8_t stored_password[5];
   
    // Read password
    for (int i = 0; i < 5; i++) {
        if (EEPROM_Read(PASS_ADDR + i, &temp) != EEPROM_OK) {
            // Use defaults
            for (int j = 0; j < 5; j++) saved_password[j] = j + 1;
            timeout_sec = 15;
            Save_Password_To_EEPROM(saved_password);
            return;
        }
        stored_password[i] = (uint8_t)temp;
    }
   
    // Read and verify checksum
    uint8_t stored_checksum;
    if (EEPROM_Read(PASS_CHECKSUM, &temp) != EEPROM_OK) {
        // Invalid, use defaults
        for (int j = 0; j < 5; j++) saved_password[j] = j + 1;
        timeout_sec = 15;
        Save_Password_To_EEPROM(saved_password);
        return;
    }
    stored_checksum = (uint8_t)temp;
   
    // Verify checksum
    if (Calculate_Checksum(stored_password, 5) != stored_checksum) {
        // Checksum failed, use defaults
        for (int j = 0; j < 5; j++) saved_password[j] = j + 1;
        timeout_sec = 15;
        Save_Password_To_EEPROM(saved_password);
        return;
    }
   
    // Valid, copy to saved_password
    for (int i = 0; i < 5; i++) {
        saved_password[i] = stored_password[i];
    }
   
    // Load timeout
    if (EEPROM_Read(TIMEOUT_ADDR, &temp) == EEPROM_OK) {
        timeout_sec = (uint8_t)temp;
        if (timeout_sec < 5 || timeout_sec > 60) timeout_sec = 15;
    } else {
        timeout_sec = 15;
    }
}
void Save_Password_To_EEPROM(const uint8_t* pw) {
    // REVISED: No init here (done in System_Init)
    // Save password bytes
    for (int i = 0; i < 5; i++) {
        EEPROM_Write(PASS_ADDR + i, pw[i]);
    }
    // Save checksum
    uint8_t checksum = Calculate_Checksum(pw, 5);
    EEPROM_Write(PASS_CHECKSUM, checksum);
}
void Save_Timeout_To_EEPROM(uint8_t sec)
{
    // REVISED: No init here
    EEPROM_Write(TIMEOUT_ADDR, sec);
}
// ==================== Password Compare ====================
bool Compare_Password(const uint8_t* entered)
{
    for (int i = 0; i < 5; i++)
        if (entered[i] != saved_password[i])
            return false;
    return true;
}
// ==================== Process Incoming Command ====================
void Process_Command(void)
{
    if (rx_index == 0) return;
    // REVISED: Fixed to use lockout_active directly (removed Is_Lockout_Active)
    if (lockout_active || door_busy){
        Send_Error(); // Or specific lockout message
        return;
    }
    uint8_t cmd = rx_buffer[0];
    switch (cmd)
    {
        case CMD_SET_PASS:
            if (rx_index == 6)
            {
                for (int i = 0; i < 5; i++) saved_password[i] = rx_buffer[i+1];
                Save_Password_To_EEPROM(saved_password);
                Send_OK();
            }
            break;
        case CMD_CHK_PASS:
            if (rx_index == 6)
            {
                door_busy = true; // REVISED: Set busy during operation
                if (Compare_Password(&rx_buffer[1]))
                {
                    wrong_attempts = 0;
                    Motor_Unlock();
                    Timer_DelaySec(timeout_sec);
                    Motor_Lock();
                    Send_Unlock();
                }
                else
                {
                    wrong_attempts++;
                    Send_WrongPass(wrong_attempts);
                    if (wrong_attempts >= 3)
                    {
                        wrong_attempts = 0;
                        Send_Lockout();
                        Start_Lockout();
                    }
                }
                door_busy = false; // REVISED: Clear busy
            }
            break;
        case CMD_SAVE_TIMEOUT:
            if (rx_index == 2)
            {
                timeout_sec = rx_buffer[1];
                if (timeout_sec < 5) timeout_sec = 5;
                if (timeout_sec > 60) timeout_sec = 60;
                Save_Timeout_To_EEPROM(timeout_sec);
                Send_OK();
            }
            break;
        default:
            Send_Error();
            break;
    }
}