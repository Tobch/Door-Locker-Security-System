# Door-Locker-Security-System

This project aims to give hands-on experience in:
•Layered embedded software architecture (MCAL, HAL, Application)
•Inter-microcontroller communication using UART
•Persistent data storage using EEPROM
•Timer-based control (e.g., for door actuation, lockout timing)
•Security feature implementation (e.g., password handling, lockout)
•Systematic software testing and documentation
•Professional engineering practices (e.g., coding standards, resource measurement)


Project Overview
The Door Locker Security System allows entry only to users who provide the correct password. The system is split into two microcontroller-based ECUs:
•HMI_ECU (Human-Machine Interface ECU):
Responsible for interacting with the user via an LCD, keypad, potentiometer, and RGB LED.
•Control_ECU:
Responsible for making decisions based on user input, controlling the door (via motor), managing EEPROM storage, and activating the alarm when necessary.
Key Features:
•Password-based access control
•EEPROM-based persistent storage
•UART-based communication between ECUs
•Motor control for door locking/unlocking
•Alarm system using a buzzer
•Timeout setting via a potentiometer
•Visual status indication using RGB LEDs