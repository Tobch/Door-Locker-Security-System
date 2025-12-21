#include "tm4c123gh6pm.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "lcd.h"
#include "keypad.h"
#include "uart.h"
#include "uart_protocol.h"
#include "adc.h"
#include "rgb.h"
#include "utils.h"
#include <stdio.h>

/* ====== Config ====== */
#define PASSWORD_LEN 5
#define RX_BUF_SIZE 16
/* ====== States ====== */
typedef enum {
    S_SETUP_PASS = 0,
    S_MAIN_MENU,
    S_OPEN_PASS,
    S_CHANGE_OLD,
    S_CHANGE_NEW,
    S_TIMEOUT_ADJ
} hmi_state_t;
/* ====== Globals ====== */
static hmi_state_t state = S_SETUP_PASS;
static char typed[PASSWORD_LEN+1];
static uint8_t pwd_index = 0;
/* UART Rx buffering */
static volatile uint8_t rx_temp_buf[RX_BUF_SIZE];
static volatile uint8_t rx_temp_index = 0;
static volatile bool rx_ready = false;
static uint8_t rx_msg[RX_BUF_SIZE];
static uint8_t rx_msg_len = 0;
/* awaiting OK flags */
typedef enum {
    NONE=0,
    AWAIT_SET_PASS,
    AWAIT_SAVE_TIMEOUT,
    AWAIT_CHANGE_PASS,
    AWAIT_CHECK_PASS
} await_t;
static await_t awaiting = NONE;
static void copy_rx_message(void);
static void handle_control_message(void);
/* ====== HELPER FUNCTIONS ====== */
static void show_main_menu(void) {
    LCD_Clear();
    LCD_Print("A:Open B:Change");
    LCD_Command(0xC0);
    LCD_Print("*:Timeout");
}
static void reset_password_buffer(void) {
    memset(typed, 0, sizeof(typed));
    pwd_index = 0;
}
// REVISED: Removed LCD clear/print from collect_password for caller control. Added rx handling.
static bool collect_password(char *out_buf) {
    uint8_t idx = 0;
    while (idx < PASSWORD_LEN) {
        if (rx_ready) {
            copy_rx_message();
            handle_control_message();
        }
       
        uint8_t k = Keypad_GetKey();
       
        if (k == 0xFF) {
            Delay_ms(10);
            continue;
        }
       
        if (k >= '0' && k <= '9') {
            out_buf[idx++] = (char)k;
            LCD_Data('*');
        } else if (k == '#') {
            reset_password_buffer();
            return false;
        }
    }
    out_buf[PASSWORD_LEN] = '\0';
    return true;
}
static uint8_t adc_to_timeout(uint16_t adc) {
    uint32_t v = (uint32_t)adc * 25u; // 0..(4095*25)
    v = v / 4095u; // 0..25
    v += 5u; // 5..30
    return (uint8_t)v;
}
static void copy_rx_message(void) {
    rx_msg_len = rx_temp_index;
    if (rx_msg_len > 0) {
        if (rx_msg_len > RX_BUF_SIZE) rx_msg_len = RX_BUF_SIZE;
        memcpy((void*)rx_msg, (const void*)rx_temp_buf, rx_msg_len);
    }
    rx_temp_index = 0;
    rx_ready = false;
}
/* ====== UART INTERRUPT HANDLER ====== */
void UART2_Handler(void) {          // Changed from UART3_Handler
    uint8_t b = UART_ReceiveByte();
   
    if (b == EOT) {
        // EOT received - message complete, don't store EOT in buffer
        rx_ready = true;
    } else {
        if (rx_temp_index < RX_BUF_SIZE - 1) {
            rx_temp_buf[rx_temp_index++] = b;
        } else {
            // Buffer overflow - reset
            rx_temp_index = 0;
        }
    }
   
    UART2_ICR_R = 0x10;              // clear RX interrupt flag (was UART3_ICR_R)
}
/* ====== HANDLE CONTROL MESSAGES ====== */
static void handle_control_message(void) {
    if (rx_msg_len == 0) return;
    uint8_t cmd = rx_msg[0];
   
    switch (cmd) {
        case CMD_OPEN_DOOR:
            LCD_Clear();
            LCD_Print("Door Unlocked");
            RGB_Set(1<<3); // Green LED
            Delay_ms(2000);
            RGB_Set(0);
            state = S_MAIN_MENU;
            show_main_menu();
            awaiting = NONE;
            break;
           
        case CMD_WRONG_PASS:
            if (rx_msg_len >= 2) {
                uint8_t attempt = rx_msg[1];
                LCD_Clear();
                LCD_Print("Wrong Password");
                LCD_Command(0xC0);
               
                char buf[16];
                sprintf(buf, "Attempt %u/3", (unsigned)attempt);
                LCD_Print(buf);
                Delay_ms(1500);
               
                if (state == S_OPEN_PASS) {
                    reset_password_buffer();
                    LCD_Clear();
                    LCD_Print("Enter Pass:");
                    LCD_Command(0xC0);
                } else if (state == S_CHANGE_OLD) {
                    LCD_Clear();
                    LCD_Print("Wrong Old Pass!");
                    Delay_ms(1500);
                    state = S_MAIN_MENU;
                    show_main_menu();
                    awaiting = NONE;
                }
            }
            break;
           
        case CMD_LOCKOUT:
            LCD_Clear();
            LCD_Print("*** LOCKOUT ***");
            LCD_Command(0xC0);
            LCD_Print("Wait 60 seconds");
           
           
            // Flash red LED for 60 seconds
            for (int i = 0; i < 60; i++) {
                RGB_Set(1<<1); // Red LED on (assuming PF1 is red)
                Delay_ms(500);
                RGB_Set(0);
                Delay_ms(500);
            }
           
           
            state = S_MAIN_MENU;
            show_main_menu();
            awaiting = NONE;
            break;
           
        case CMD_OK:
            if (awaiting == AWAIT_CHECK_PASS && state == S_CHANGE_OLD) {
                state = S_CHANGE_NEW;
                LCD_Clear();
                LCD_Print("New Pass:");
                LCD_Command(0xC0);
                awaiting = NONE;
            } else if (awaiting == AWAIT_SET_PASS) {
                LCD_Clear();
                LCD_Print("Password Saved");
                Delay_ms(1000);
                state = S_MAIN_MENU;
                show_main_menu();
                awaiting = NONE;
            } else if (awaiting == AWAIT_SAVE_TIMEOUT) {
                LCD_Clear();
                LCD_Print("Timeout Saved");
                Delay_ms(1000);
                state = S_MAIN_MENU;
                show_main_menu();
                awaiting = NONE;
            } else if (awaiting == AWAIT_CHANGE_PASS) {
                LCD_Clear();
                LCD_Print("Password Changed");
                Delay_ms(1000);
                state = S_MAIN_MENU;
                show_main_menu();
                awaiting = NONE;
            } else {
                LCD_Clear();
                LCD_Print("OK");
                Delay_ms(600);
                show_main_menu();
                awaiting = NONE;
            }
            break;
           
        case CMD_ERROR:
            LCD_Clear();
            LCD_Print("ERROR!");
            Delay_ms(800);
            show_main_menu();
            awaiting = NONE;
            break;
           
        default:
            break;
    }
   
    rx_msg_len = 0;
}
/* ====== SYSTEM INIT ====== */
static void system_init(void) {
    SYSCTL_RCGCGPIO_R |= 0x3F; // enable A-F
    while ((SYSCTL_PRGPIO_R & 0x3F) == 0);
    SYSCTL_RCGCUART_R |= 0x08;
    SYSCTL_RCGCADC_R |= 0x01;
    // NVIC_ST_CTRL_R |= 0x02;
   
    Delay_Init();
    LCD_Init();
    Keypad_Init();
    UART_Init(9600);
    ADC_Init();
    RGB_Init();
   
    // Enable UART RX interrupt
    UART2_IM_R |= 0x10;              // RX IM (RXIM) (was UART3_IM_R)
    NVIC_EN1_R |= (1 << 17);         // Enable UART2 interrupt - IRQ 49, bit 17 in EN0 (was NVIC_EN1_R bit 27)
   
    // Enable global interrupts
    __asm(" CPSIE I");
}
/* ====== PASSWORD CONFIRMATION STATE ====== */
static void handle_setup_password(void) {
    // If already waiting for response, don't do anything
    if (awaiting == AWAIT_SET_PASS) {
        return;
    }
    
    char pass1[6], pass2[6];
   
    LCD_Clear();
    LCD_Print("Set Password:");
    LCD_Command(0xC0); // REVISED: Caller handles prompt
    if (collect_password(pass1)) {
        LCD_Clear();
        LCD_Print("Confirm Pass:");
        LCD_Command(0xC0);
        if (collect_password(pass2)) {
            if (strncmp(pass1, pass2, 5) == 0) {
                strncpy(typed, pass1, 5);
                typed[5] = '\0';
                Send_SetPassword(typed);
                awaiting = AWAIT_SET_PASS;
                LCD_Clear();
                LCD_Print("Sending...");
            } else {
                LCD_Clear();
                LCD_Print("Mismatch! Retry");
                Delay_ms(1500);
                // REVISED: Reset prompt on retry
                LCD_Clear();
                LCD_Print("Set Password:");
                LCD_Command(0xC0);
            }
        } else {
            // Cancel: REVISED - Reset prompt
            LCD_Clear();
            LCD_Print("Set Password:");
            LCD_Command(0xC0);
        }
    } else {
        // Cancel: REVISED - Reset prompt
        LCD_Clear();
        LCD_Print("Set Password:");
        LCD_Command(0xC0);
    }
}
/* ====== OPEN DOOR STATE ====== */
static void handle_open_door(void) {
    uint8_t key = Keypad_GetKey();
   
    if (key != 0xFF) {
        if (key >= '0' && key <= '9') {
            if (pwd_index < PASSWORD_LEN) {
                typed[pwd_index++] = (char)key;
                LCD_Data('*');
               
                if (pwd_index == PASSWORD_LEN) {
                    typed[PASSWORD_LEN] = '\0';
                    Send_CheckPassword(typed);
                    awaiting = AWAIT_CHECK_PASS;
                    LCD_Clear();
                    LCD_Print("Checking...");
                }
            }
        } else if (key == '#') {
            // Cancel
            reset_password_buffer();
            state = S_MAIN_MENU;
            show_main_menu();
        }
    }
}
/* ====== CHANGE PASSWORD STATES ====== */
static void handle_change_old(void) {
    uint8_t key = Keypad_GetKey();
   
    if (key != 0xFF) {
        if (key >= '0' && key <= '9') {
            if (pwd_index < PASSWORD_LEN) {
                typed[pwd_index++] = (char)key;
                LCD_Data('*');
               
                if (pwd_index == PASSWORD_LEN) {
                    typed[PASSWORD_LEN] = '\0';
                    Send_CheckPassword(typed);
                    awaiting = AWAIT_CHECK_PASS;
                    LCD_Clear();
                    LCD_Print("Checking...");
                }
            }
        } else if (key == '#') {
            // Cancel
            reset_password_buffer();
            state = S_MAIN_MENU;
            show_main_menu();
        }
    }
}
static void handle_change_new(void) {
    char pass1[6], pass2[6];
   
    LCD_Clear();
    LCD_Print("New Password:");
    LCD_Command(0xC0); // REVISED: Caller handles prompt
    if (collect_password(pass1)) {
        LCD_Clear();
        LCD_Print("Confirm New:");
        LCD_Command(0xC0);
        if (collect_password(pass2)) {
            if (strncmp(pass1, pass2, 5) == 0) {
                strncpy(typed, pass1, 5);
                typed[5] = '\0';
                Send_SetPassword(typed);
                awaiting = AWAIT_CHANGE_PASS;
                LCD_Clear();
                LCD_Print("Saving...");
            } else {
                LCD_Clear();
                LCD_Print("Mismatch! Retry");
                Delay_ms(1500);
                // REVISED: Reset prompt on retry
                LCD_Clear();
                LCD_Print("New Password:");
                LCD_Command(0xC0);
            }
        } else {
            // Cancel: REVISED - Reset prompt
            LCD_Clear();
            LCD_Print("New Password:");
            LCD_Command(0xC0);
        }
    } else {
        // Cancel: REVISED - Reset prompt
        LCD_Clear();
        LCD_Print("New Password:");
        LCD_Command(0xC0);
    }
}
/* ====== TIMEOUT ADJUSTMENT STATE ====== */
static void handle_timeout_adjust(void) {
    static uint8_t last_secs = 0xFF;
   
    // Show live timeout reading
    uint16_t adc = ADC_Read();
    uint8_t secs = adc_to_timeout(adc);
   
    if (secs != last_secs) {
        LCD_Clear();
        LCD_Print("Timeout (sec):");
        LCD_Command(0xC0);
        char buf[16];
        sprintf(buf, " %u Save:#", (unsigned)secs);
        LCD_Print(buf);
        last_secs = secs;
    }
   
    // Check for keypress
    uint8_t key = Keypad_GetKey();
    if (key == '#') {
        // Save timeout
        Send_SaveTimeout(secs);
        awaiting = AWAIT_SAVE_TIMEOUT;
        LCD_Clear();
        LCD_Print("Saving...");
        Delay_ms(200);
        state = S_MAIN_MENU;
    } else if (key == '*') {
        // Cancel
        state = S_MAIN_MENU;
        show_main_menu();
    }
    // REVISED: Add small delay for debounce/stability (main loop has 10ms, but extra here)
    Delay_ms(50);
}
/* ====== MAIN FUNCTION ====== */
int main(void) {
    system_init();
   
    // Initial UI
    LCD_Clear();
    LCD_Print("Welcome!");
    Delay_ms(800);
   
    // Start in setup password mode
    state = S_SETUP_PASS;
    LCD_Clear();
    LCD_Print("Set Password:");
    LCD_Command(0xC0); // REVISED: Initial prompt here
   
    while (1) {
        // ====== Handle incoming UART messages ======
        if (rx_ready) {
            copy_rx_message();
            handle_control_message();
        }
       
        // ====== Handle state machine ======
        switch (state) {
            case S_SETUP_PASS:
                handle_setup_password();
                break;
               
            case S_MAIN_MENU:
                // Check for menu selection key
                uint8_t key = Keypad_GetKey();
                if (key != 0xFF) {
                    if (key == 'A') {
                        state = S_OPEN_PASS;
                        reset_password_buffer();
                        LCD_Clear();
                        LCD_Print("Enter Pass:");
                        LCD_Command(0xC0);
                    } else if (key == 'B') {
                        state = S_CHANGE_OLD;
                        reset_password_buffer();
                        LCD_Clear();
                        LCD_Print("Old Pass:");
                        LCD_Command(0xC0);
                    } else if (key == '*') {
                        state = S_TIMEOUT_ADJ;
                        LCD_Clear();
                        LCD_Print("Adjust Timeout");
                        LCD_Command(0xC0);
                    }
                }
                break;
               
            case S_OPEN_PASS:
                handle_open_door();
                break;
               
            case S_CHANGE_OLD:
                handle_change_old();
                break;
               
            case S_CHANGE_NEW:
                handle_change_new();
                break;
               
            case S_TIMEOUT_ADJ:
                handle_timeout_adjust();
                break;
               
            default:
                state = S_MAIN_MENU;
                show_main_menu();
                break;
        }
       
        // Small delay to prevent CPU hogging
        Delay_ms(10);
    }
   
    return 0;
}