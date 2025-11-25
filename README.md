# Door Locker Security System

The **Door Locker Security System** is a fully embedded project designed to provide secure, reliable, and user-friendly access control. It follows a **layered software architecture** and demonstrates professional embedded system development practices across design, implementation, and testing.

## 🎯 Project Objectives

This project aims to provide hands-on experience in:

* Layered embedded software architecture (**MCAL, HAL, Application**)
* Inter-microcontroller communication using **UART**
* Persistent data storage with **EEPROM**
* Timer-based control for operations such as door motion and lockout timing
* Security feature implementation (password handling, verification, lockout logic)
* Systematic software testing and documentation
* Professional engineering practices (coding standards, modularity, resource evaluation)

---

## 🏛️ System Overview

The system is composed of **two microcontroller-based ECUs**, each with a distinct responsibility:

### **1. HMI_ECU (Human-Machine Interface)**

Handles all user interactions, including:

* LCD display for messages
* Keypad for password entry
* Potentiometer for timeout configuration
* RGB LED for visual status indication

### **2. Control_ECU**

Responsible for system decision-making:

* Verifies user input
* Controls the door lock mechanism (via DC motor)
* Manages password storage using EEPROM
* Activates alarm/buzzer during security breaches
* Communicates with HMI_ECU using UART

---

## 🔑 Key Features

* Password-based access control
* EEPROM-based persistent password storage
* UART communication between HMI and Control ECUs
* Motor-controlled door locking and unlocking
* Buzzer-based alarm system
* Adjustable timeout using a potentiometer
* RGB LED status indication
