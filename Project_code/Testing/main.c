
/*****************************************************************************
 * File: main.c
 * Description: Example main for testing the 4x4 keypad driver
 * Author: Ahmedhh
 * Date: November 27, 2025
 *****************************************************************************/

#include "keypad.h"
#include "dio.h"
#include <stdio.h>

/*
 * Main function
 * Continuously reads keypad and outputs pressed key to console.
 * Replace printf with LCD/UART output as needed for your hardware.
 */
int main()
{
    Keypad_Init(); // Initialize keypad pins
     printf("Hello");

    while (1)
    {
        char key = Keypad_GetKey(); // Get pressed key
        if (key)
        {
            printf("%c\n", key); // Output key to console
        }
    }
}
