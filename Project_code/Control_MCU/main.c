#include "tm4c123gh6pm.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "uart.h"
#include "uart_protocol.h"
#include "timer.h"
#include "motor.h"
#include "buzzer.h"
#include "eeprom.h"
#include "utils.h"

/* ====== EEPROM Addresses ====== */
#define PASS_ADDR 0x000
#define PASS_CHECKSUM 0x005
#define TIMEOUT_ADDR 0x008

/* ====== Global Variables ====== */
static uint8_t saved_password[5] = {1, 2, 3, 4, 5}; // Default password
static uint8_t timeout_sec = 15; // Default 15 seconds
static uint8_t wrong_attempts = 0;
static bool system_ready = false;
static volatile bool lockout_active = false;
static volatile bool door_busy = false;

/* ====== UART RX Buffer ====== */
#define RX_BUF_SIZE 10
static uint8_t rx_buffer[RX_BUF_SIZE];
static uint8_t rx_index = 0;

/* ====== Function Prototypes ====== */
static void System_Init(void);
static void Load_Config_From_EEPROM(void);
static void Save_Password_To_EEPROM(const uint8_t* pw);
static void Save_Timeout_To_EEPROM(uint8_t sec);
static bool Compare_Password(const uint8_t* entered);
static void Process_Command(void);
static void Start_Lockout(void);
static uint8_t Calculate_Checksum(const uint8_t *data, uint8_t len);

/* ====== UART2 Interrupt Handler ====== */
void UART2_Handler(void)
{
    uint8_t byte = UART_ReceiveByte();
    
    if (byte == EOT) {
        // End of transmission - process command
        if (rx_index > 0) {
            Process_Command();
        }
        rx_index = 0;
    } else if (rx_index < RX_BUF_SIZE - 1) {
        rx_buffer[rx_index++] = byte;
    }
    
    UART2_ICR_R = 0x10; // Clear RX interrupt
}

/* ====== Main Function ====== */
int main(void)
{
    System_Init();
    Load_Config_From_EEPROM();
    system_ready = true;
    
    while (1) {
        __asm(" WFI"); // Wait For Interrupt
    }
}

/* ====== Checksum Calculation ====== */
static uint8_t Calculate_Checksum(const uint8_t *data, uint8_t len) {
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len; i++) {
        checksum ^= data[i];
        checksum += 17; // Simple obfuscation
    }
    return checksum;
}

/* ====== System Initialization ====== */
static void System_Init(void)
{
    // Enable clocks for required peripherals
    SYSCTL_RCGCGPIO_R |= 0x02; // Enable GPIO Port B
    SYSCTL_RCGCGPIO_R |= 0x08; // Enable GPIO Port D
    SYSCTL_RCGCPWM_R |= 0x01;  // Enable PWM0
    SYSCTL_RCGCTIMER_R |= 0x01; // Enable Timer0
    
    // Wait for clocks to be ready
    while ((SYSCTL_PRGPIO_R & 0x02) == 0);
    while ((SYSCTL_PRGPIO_R & 0x08) == 0);
    
    // Initialize peripherals
    Delay_Init();
    UART_Init(9600);
    Timer_Init();
    Motor_Init();
    Buzzer_Init();
    EEPROM_Init();
    
    // Enable UART RX interrupt
    UART2_IM_R |= 0x10; // Enable RX interrupt (RXIM)
    
    // Set priority for UART2 interrupt (priority 2)
    NVIC_PRI12_R = (NVIC_PRI12_R & 0xFF00FFFF) | (2 << 21);
    
    // Enable UART2 interrupt (IRQ 49 = bit 17 in NVIC_EN1)
    NVIC_EN1_R |= (1 << 17);
    
    // Enable global interrupts
    __asm(" CPSIE I");
}

/* ====== Lockout Function ====== */
static void Start_Lockout(void) {
    lockout_active = true;
    Buzzer_On(); // Continuous alarm during lockout
    
    // Flash buzzer for 60 seconds (more audible)
    for (int i = 0; i < 60; i++) {
        Buzzer_On();
        Delay_ms(900);
        Buzzer_Off();
        Delay_ms(100);
    }
    
    Buzzer_Off();
    lockout_active = false;
    wrong_attempts = 0; // Reset attempts after lockout
}

/* ====== EEPROM Functions ====== */
static void Load_Config_From_EEPROM(void) {
    uint32_t temp;
    uint8_t stored_password[5];
    bool valid = true;
    
    // Read password from EEPROM
    for (int i = 0; i < 5; i++) {
        if (EEPROM_Read(PASS_ADDR + i, &temp) != EEPROM_OK) {
            valid = false;
            break;
        }
        stored_password[i] = (uint8_t)temp;
    }
    
    if (valid) {
        // Read checksum
        if (EEPROM_Read(PASS_CHECKSUM, &temp) != EEPROM_OK) {
            valid = false;
        } else {
            uint8_t stored_checksum = (uint8_t)temp;
            if (Calculate_Checksum(stored_password, 5) != stored_checksum) {
                valid = false;
            }
        }
    }
    
    if (!valid) {
        // Use default password and save it
        for (int i = 0; i < 5; i++) {
            saved_password[i] = i + 1;
        }
        Save_Password_To_EEPROM(saved_password);
    } else {
        // Copy valid password
        for (int i = 0; i < 5; i++) {
            saved_password[i] = stored_password[i];
        }
    }
    
    // Load timeout
    if (EEPROM_Read(TIMEOUT_ADDR, &temp) == EEPROM_OK) {
        timeout_sec = (uint8_t)temp;
        if (timeout_sec < 5) timeout_sec = 5;
        if (timeout_sec > 30) timeout_sec = 30; // Project spec: 5-30 seconds
    } else {
        timeout_sec = 15;
        Save_Timeout_To_EEPROM(timeout_sec);
    }
}

static void Save_Password_To_EEPROM(const uint8_t* pw) {
    for (int i = 0; i < 5; i++) {
        EEPROM_Write(PASS_ADDR + i, pw[i]);
    }
    
    // Save checksum
    uint8_t checksum = Calculate_Checksum(pw, 5);
    EEPROM_Write(PASS_CHECKSUM, checksum);
}

static void Save_Timeout_To_EEPROM(uint8_t sec) {
    // Ensure valid range
    if (sec < 5) sec = 5;
    if (sec > 30) sec = 30;
    EEPROM_Write(TIMEOUT_ADDR, sec);
}

/* ====== Password Comparison ====== */
static bool Compare_Password(const uint8_t* entered) {
    for (int i = 0; i < 5; i++) {
        if (entered[i] != saved_password[i])
            return false;
    }
    return true;
}

/* ====== Process Incoming Commands ====== */
static void Process_Command(void) {
    if (rx_index == 0) return;
    
    // Check system state
    if (!system_ready) {
        Send_Error();
        return;
    }
    
    if (lockout_active || door_busy) {
        Send_Error();
        return;
    }
    
    uint8_t cmd = rx_buffer[0];
    
    switch (cmd) {
        case CMD_SET_PASS:
            if (rx_index == 6) { // CMD + 5 bytes + EOT
                // Extract password bytes (they're sent as 0-9, not ASCII)
                uint8_t new_password[5];
                for (int i = 0; i < 5; i++) {
                    new_password[i] = rx_buffer[i + 1];
                }
                
                // Save new password
                for (int i = 0; i < 5; i++) {
                    saved_password[i] = new_password[i];
                }
                Save_Password_To_EEPROM(saved_password);
                Send_OK();
            } else {
                Send_Error();
            }
            break;
            
        case CMD_CHK_PASS:
            if (rx_index == 6) {
                door_busy = true;
                
                uint8_t entered_password[5];
                for (int i = 0; i < 5; i++) {
                    entered_password[i] = rx_buffer[i + 1];
                }
                
                if (Compare_Password(entered_password)) {
                    wrong_attempts = 0;
                    
                    // Unlock door
                    Motor_Unlock();
                    
                    // Wait for timeout period
                    Timer_DelaySec(timeout_sec);
                    
                    // Relock door
                    Motor_Lock();
                    
                    Send_Unlock();
                } else {
                    wrong_attempts++;
                    Send_WrongPass(wrong_attempts);
                    
                    if (wrong_attempts >= 3) {
                        Send_Lockout();
                        Start_Lockout();
                        wrong_attempts = 0;
                    }
                }
                door_busy = false;
            } else {
                Send_Error();
            }
            break;
            
        case CMD_SAVE_TIMEOUT:
            if (rx_index == 2) { // CMD + 1 byte + EOT
                timeout_sec = rx_buffer[1];
                Save_Timeout_To_EEPROM(timeout_sec);
                Send_OK();
            } else {
                Send_Error();
            }
            break;
            
        default:
            Send_Error();
            break;
    }
}