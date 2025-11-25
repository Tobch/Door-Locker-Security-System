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

/* ====== Config ====== */
#define PASSWORD_LEN 5
#define RX_BUF_SIZE  16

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

/* typed password buffer */
static char typed[PASSWORD_LEN+1]; // NUL terminated for convenience

/* UART Rx buffering (ISR writes into rx_temp_buf; main loop consumes rx_msg copy) */
static volatile uint8_t rx_temp_buf[RX_BUF_SIZE];
static volatile uint8_t rx_temp_index = 0;
static volatile bool rx_ready = false;
static uint8_t rx_msg[RX_BUF_SIZE];
static uint8_t rx_msg_len = 0;

/* awaiting OK flags (so UI can react to CMD_OK) */
typedef enum { NONE=0, AWAIT_SET_PASS, AWAIT_SAVE_TIMEOUT, AWAIT_CHANGE_PASS, AWAIT_CHECK_PASS } await_t;
static await_t awaiting = NONE;

/* helper to display menu */
static void show_main_menu(void)
{
    LCD_Clear();
    LCD_Print("+ Open  - Change");
    LCD_Command(0xC0); // second line
    LCD_Print("* Timeout");
}

/* helper: collect 5 digits from keypad, show '*' as typed
   returns true when 5 digits collected, false if aborted.
   Abortion keys not used here; caller may re-prompt.
*/
static bool collect_password(char *out_buf)
{
    uint8_t idx = 0;
    LCD_Clear();
    LCD_Print("Enter 5 digits:");
    LCD_Command(0xC0);
    while (idx < PASSWORD_LEN) {
        uint8_t k = Keypad_GetKey();
        if (k == 0xFF) continue;
        if (k >= '0' && k <= '9') {
            out_buf[idx++] = (char)k;
            LCD_Data('*');
            // small debounce already in keypad driver
        }
        // ignore other keys
    }
    out_buf[PASSWORD_LEN] = '\0';
    return true;
}

/* compute timeout secs from ADC (0..4095) -> 5..30 seconds */
static uint8_t adc_to_timeout(uint16_t adc)
{
    uint32_t v = (uint32_t)adc * 25u;            // 0..(4095*25)
    v = v / 4095u;                              // 0..25
    v += 5u;                                    // 5..30
    return (uint8_t)v;
}

/* copy rx_temp_buf -> rx_msg (atomic-ish). Called in main loop when rx_ready true */
static void copy_rx_message(void)
{
    
    rx_msg_len = rx_temp_index;
    if (rx_msg_len > 0) {
        if (rx_msg_len > RX_BUF_SIZE) rx_msg_len = RX_BUF_SIZE;
        memcpy((void*)rx_msg, (const void*)rx_temp_buf, rx_msg_len);
    }
    rx_temp_index = 0;
    rx_ready = false;
    
}

/* Main handler for messages received from Control_MCU (called from main loop) */
static void handle_control_message(void)
{
    if (rx_msg_len == 0) return;
    uint8_t cmd = rx_msg[0];

    switch (cmd) {
        case CMD_OPEN_DOOR:
            LCD_Clear();
            LCD_Print("Door Unlocked");
            RGB_Set(1<<1); 
            Delay_ms(1000);
            RGB_Set(0);
            // After door opens, return to main menu
            state = S_MAIN_MENU;
            show_main_menu();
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
                
                // Handle based on current state
                if (state == S_OPEN_PASS) {
                    LCD_Clear(); LCD_Print("Enter Pass:");
                    LCD_Command(0xC0);
                } else if (state == S_CHANGE_OLD) {
                    // Wrong old password - go back to main menu
                    LCD_Clear(); 
                    LCD_Print("Wrong Old Pass!");
                    Delay_ms(1500);
                    state = S_MAIN_MENU;
                    show_main_menu();
                    awaiting = NONE;
                } // ← ADDED MISSING CLOSING BRACE HERE
            }
            break;

        case CMD_LOCKOUT:
            LCD_Clear();
            LCD_Print("LOCKOUT!!!");
            LCD_Command(0xC0);
            LCD_Print("Wait 60s");  // it was 60s in the buzzer but now it's 5sec so i will change the message on time selection, this message is to be shown after 3 wrong passwords
            for (int i=0;i<6;i++){
                RGB_Set(1<<2); // blue blink
                Delay_ms(300);
                RGB_Set(0);
                Delay_ms(200);
            }
            state = S_MAIN_MENU;
            show_main_menu();
            break;

        case CMD_OK:
            // OK received: act based on what we were awaiting
            if (awaiting == AWAIT_CHECK_PASS && state == S_CHANGE_OLD) {  // ← FIXED CONDITION
                // Old password verified OK - now move to new password
                state = S_CHANGE_NEW;
                LCD_Clear(); 
                LCD_Print("New Pass:");
                LCD_Command(0xC0);
                awaiting = NONE;
            } else if (awaiting == AWAIT_CHECK_PASS && state == S_OPEN_PASS) {  // ← ADDED THIS CASE
                // Password correct for door opening (handled by CMD_OPEN_DOOR)
                // Nothing to do here - CMD_OPEN_DOOR already handled it
                awaiting = NONE;
            } else if (awaiting == AWAIT_SET_PASS) {  // ← FIXED ORDER
                LCD_Clear(); LCD_Print("Password Saved");
                Delay_ms(1000);
                state = S_MAIN_MENU;
                show_main_menu();
                awaiting = NONE;
            } else if (awaiting == AWAIT_SAVE_TIMEOUT) {
                LCD_Clear(); LCD_Print("Timeout Saved");
                Delay_ms(1000);
                state = S_MAIN_MENU;
                show_main_menu();
                awaiting = NONE;
            } else if (awaiting == AWAIT_CHANGE_PASS) {
                LCD_Clear(); LCD_Print("Password Changed");
                Delay_ms(1000);
                state = S_MAIN_MENU;
                show_main_menu();
                awaiting = NONE;
            } else {
                // general OK: show brief message
                LCD_Clear(); LCD_Print("OK");
                Delay_ms(600);
                show_main_menu();
                awaiting = NONE;
            }
            break;

        case CMD_ERROR:
            LCD_Clear(); LCD_Print("ERROR!");
            Delay_ms(800);
            show_main_menu();
            awaiting = NONE;
            break;

        default:
            break;
    }

    rx_msg_len = 0;
}

/* UART0 interrupt: collect bytes until EOT.
   Keep ISR minimal: only buffer bytes and set rx_ready flag when EOT received.
*/
void UART0_Handler(void)
{
    uint8_t b = UART_ReceiveByte();

    if (b == EOT) {
        // mark ready - copy will be done in main context
        rx_temp_buf[rx_temp_index++] = b; // keep EOT if desired
        rx_ready = true;
    } else {
        if (rx_temp_index < RX_BUF_SIZE) {
            rx_temp_buf[rx_temp_index++] = b;
        } else {
            // overflow: reset pointer to avoid overrun
            rx_temp_index = 0;
        }
    }

    // clear RX interrupt in UART (implementation dependent)
    UART0_ICR_R = 0x10; // clear RX interrupt flag (bit for RX)
}

/* ====== System init ====== */
static void system_init(void)
{
    SYSCTL_RCGCGPIO_R |= 0x3F; // enable A-F
    while ((SYSCTL_PRGPIO_R & 0x3F) == 0);
    SYSCTL_RCGCUART_R |= 0x01;
    SYSCTL_RCGCADC_R  |= 0x01;

    Delay_Init();
    LCD_Init();
    Keypad_Init();
    UART_Init(9600);
    ADC_Init();
    RGB_Init();

    // enable UART RX interrupt
    UART0_IM_R |= 0x10;      // RX IM (RXIM)
    NVIC_EN0_R |= (1 << 5);  // IRQ5 = UART0
    __asm(" CPSIE I");       // enable global interrupts
}

/* ====== Main ====== */
int main(void)
{
    system_init();

    // initial UI
    LCD_Clear();
    LCD_Print("Welcome!");
    Delay_ms(800);

    // start in setup mode if you want first-run; otherwise MAIN_MENU
    state = S_SETUP_PASS;
    LCD_Clear();
    LCD_Print("Set Password:");

    while (1) {
        // If an incoming UART message completed, process it in main context
        if (rx_ready) {
            copy_rx_message();
            handle_control_message();
        }

        switch (state) {
            case S_SETUP_PASS: {
                // collect 5 digits, send to Control MCU as initial password
                if (collect_password(typed)) {
                    // send to control
                    Send_SetPassword(typed);
                    awaiting = AWAIT_SET_PASS;
                    LCD_Clear(); LCD_Print("Sending...");
                    // wait for CMD_OK which will be handled by incoming messages
                    // stay in this state until OK arrives, or you can set timeout
                    // For simplicity we move to waiting mode and rely on CMD_OK handler to change state
                }
            } break;

            case S_MAIN_MENU: {
                show_main_menu();
                // wait for key
                uint8_t k = Keypad_GetKey();
                if (k == 0xFF) continue;
                if (k == '+') {
                    state = S_OPEN_PASS;
                    LCD_Clear(); LCD_Print("Enter Pass:");
                    LCD_Command(0xC0);
                } else if (k == '-') {
                    state = S_CHANGE_OLD;
                    LCD_Clear(); LCD_Print("Old Pass:");
                    LCD_Command(0xC0);
                } else if (k == '*') {
                    state = S_TIMEOUT_ADJ;
                    LCD_Clear(); LCD_Print("Adjust Timeout");
                    LCD_Command(0xC0);
                }
            } break;

                case S_OPEN_PASS: {
                    if (collect_password(typed)) {
                        Send_CheckPassword(typed);
                        awaiting = AWAIT_CHECK_PASS;
                        LCD_Clear(); LCD_Print("Checking...");
                        // Stay in this state - let handler deal with CMD_OPEN_DOOR or CMD_WRONG_PASS
                    }
                } break;

                case S_CHANGE_OLD: {
                    if (collect_password(typed)) {
                        Send_CheckPassword(typed);
                        awaiting = AWAIT_CHECK_PASS;
                        LCD_Clear(); LCD_Print("Checking...");
                        // state = S_CHANGE_NEW;  // ← COMMENTED OUT - GOOD!
                    }
                } break;

            case S_CHANGE_NEW: {
                if (collect_password(typed)) {
                    Send_SetPassword(typed);
                    awaiting = AWAIT_CHANGE_PASS;
                    LCD_Clear(); LCD_Print("Saving...");
                    // Wait for CMD_OK -> handled in handler which will return to main menu
                }
            } break;

            case S_TIMEOUT_ADJ: {
                // Show live timeout reading until user presses '#' to save
                // We'll display seconds live and accept '#' to save
                uint8_t last_secs = 0xFF;
                while (1) {
                    uint16_t adc = ADC_Read();
                    uint8_t secs = adc_to_timeout(adc);
                    if (secs != last_secs) {
                        LCD_Clear();
                        LCD_Print("Timeout (sec):");
                        LCD_Command(0xC0);
                        char buf[16];
                        sprintf(buf, "  %u   Save:#", (unsigned)secs);
                        LCD_Print(buf);
                        last_secs = secs;
                    }
                    // poll keypad for '#' (save) or '*' (cancel)
                    uint8_t k = Keypad_GetKey();
                    if (k == '#') {
                        // save
                        Send_SaveTimeout(secs);
                        awaiting = AWAIT_SAVE_TIMEOUT;
                        LCD_Clear(); LCD_Print("Saving...");
                        Delay_ms(200);
                        state = S_MAIN_MENU; // wait for OK via incoming handler
                        break;
                    } else if (k == '*') {
                        // cancel and back to main menu
                        state = S_MAIN_MENU;
                        LCD_Clear();
                        show_main_menu();
                        break;
                    }
                    Delay_ms(150);
                }
            } break;

            default:
                state = S_MAIN_MENU;
                break;
        } // switch

    } // while
    return 0;
}