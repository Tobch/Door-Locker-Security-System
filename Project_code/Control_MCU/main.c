#include "tm4c123gh6pm.h"
#include <stdint.h>
#include <stdbool.h>
#include "uart.h"
#include "uart_protocol.h"
#include "timer.h"       
#include "motor.h"       
#include "buzzer.h"    

// ==================== EEPROM Addresses ====================
#define PASS_ADDR       0x000
#define TIMEOUT_ADDR    0x008

// ==================== Global Variables ====================
uint8_t saved_password[5] = {1,2,3,4,5};   // Default password
uint8_t timeout_sec = 15;                  // Default 15 sec
uint8_t wrong_attempts = 0;
bool system_ready = false;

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
void UART0_Handler(void)
{
    uint8_t byte = UART_ReceiveByte();

    if (byte == EOT)                    // End of transmission
    {
        if (rx_index > 0)
            Process_Command();
        rx_index = 0;
    }
    else if (rx_index < RX_BUF_SIZE - 1)
    {
        rx_buffer[rx_index++] = byte;
    }

    UART0_ICR_R = 0x10;                 // Clear RX interrupt
}

// ==================== Main ====================
int main(void)
{
    System_Init();
    Load_Config_From_EEPROM();
    system_ready = true;

    while (1)
    {
        // Everything is interrupt-driven ? just wait
        __asm("  WFI");   // Wait For Interrupt (low power)
    }
}

// ==================== Initialization ====================
void System_Init(void)
{
    // Clock = 16 MHz (default)
    UART_Init(9600);                     // or 115200
    Timer_Init();                      // For delays
    Motor_Init();
    Buzzer_Init();

    // Enable UART0 interrupt
    UART0_IM_R |= 0x10;                  // RX interrupt mask
    NVIC_EN0_R |= (1 << 5);              // Enable IRQ5 (UART0)
    __asm("  CPSIE  I");                 // Global interrupt enable
}


// ==================== Load/Save EEPROM ====================
void Load_Config_From_EEPROM(void)
{
    uint32_t* ptr = (uint32_t*)PASS_ADDR;
    if (*ptr != 0xFFFFFFFF)              // Not empty
    {
        for (int i = 0; i < 5; i++)
            saved_password[i] = ((uint8_t*)ptr)[i];
        timeout_sec = ((uint8_t*)(TIMEOUT_ADDR))[0];
        if (timeout_sec < 5 || timeout_sec > 60) timeout_sec = 15;
    }
}

void Save_Password_To_EEPROM(const uint8_t* pw) {
    EEPROM_Init();
    for (int i = 0; i < 5; i++) {
        EEPROM_Write(PASS_ADDR + i, pw[i]);    // 5 Bytes
    }
}

void Save_Timeout_To_EEPROM(uint8_t sec)
{
    EEPROM_Init();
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
                        Buzzer_On(5000);        // 5 sec alarm just for demo
                        Send_Lockout();
                    }
                }
            }
            break;

        case CMD_SAVE_TIMEOUT:
            if (rx_index == 2)
            {
                timeout_sec = rx_buffer[1];
                if (timeout_sec < 5)  timeout_sec = 5;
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