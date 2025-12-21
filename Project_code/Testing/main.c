/* main.c - Control Side PC Test Mode */
#include "tm4c123gh6pm.h"
#include <stdint.h>
#include "uart.h"
#include "motor.h"
#include "buzzer.h"
#include "utils.h"

void System_Init(void);

int main(void)
{
    System_Init();

    // Send a welcome message to PC Terminal
    UART_SendString("\r\n=== Control MCU Hardware Test ===\r\n");
    UART_SendString("Press 'W' to Run Motor (Unlock)\r\n");
    UART_SendString("Press 'S' to Run Motor (Lock)\r\n");
    UART_SendString("Press 'R' to Test Buzzer\r\n");
    UART_SendString("Waiting for command...\r\n");

    while (1)
    {
        // 1. Wait for key press from PC
        uint8_t cmd = UART_ReceiveByte();
        
        // 2. Echo the key back so you see it on screen
        UART_SendByte(cmd);
        UART_SendString("\r\n");

        // 3. Execute Command
        switch (cmd)
        {
            case 'W': 
            case 'w':
                UART_SendString(">> Motor UNLOCK (CW)...\r\n");
                Motor_Start(1);      // CW Direction
                Delay_ms(20000);      // Run for 20 seconds
                Motor_Stop();
                UART_SendString(">> Motor Stopped.\r\n");
                break;

            case 'S': 
            case 's': 
                UART_SendString(">> Motor LOCK (CCW)...\r\n");
                Motor_Start(2);      // CCW Direction
                Delay_ms(20000);      // Run for 20 seconds
                Motor_Stop();
                UART_SendString(">> Motor Stopped.\r\n");
                break;

            case 'R':
            case 'r':
                UART_SendString(">> Buzzer Beep!\r\n");
                Buzzer_On();
                Delay_ms(1500);       // Beep for 1.5 second
                Buzzer_Off();
                break;

            default:
                UART_SendString("Unknown key. Use W, S, or R.\r\n");
                break;
        }
    }
}

void System_Init(void)
{
    // Initialize Drivers
    UART_Init();   // Configured for UART0 (USB)
    Motor_Init();  // PB6(PWM), PB4, PB5
    Buzzer_Init(); // PB7
    
    // Init Timer for Delay_ms
    SYSCTL_RCGCTIMER_R |= 0x01; 
    TIMER0_CTL_R = 0;
    TIMER0_CFG_R = 0;
    TIMER0_TAMR_R = 0x02;
}