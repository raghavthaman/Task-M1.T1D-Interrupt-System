# Task M1.T1D – Interrupt-Based Sense–Think–Act System

## Overview
This project implements an interrupt-driven embedded system using Arduino Uno.
The system demonstrates the use of both timer interrupts and pin change interrupts
to build a responsive Sense–Think–Act architecture.

## Features
- Pin Change Interrupts (PCI) for:
  1. PIR motion sensor
  2. Tilt sensor
  3. Push button
- Timer Interrupt (Timer1 in CTC mode) for:
  1. 1-second system heartbeat
  2. 3-second LED toggle
- Ultrasonic distance measurement
- Visual (LED) and audible (buzzer) feedback
- Clear Serial Monitor logging for TIMER, EVENT, and ACTION

## Hardware Components
- Arduino Uno
- PIR sensor
- Tilt sensor
- Ultrasonic sensor (HC-SR04)
- Push button
- LEDs (Red, Yellow)
- Buzzer
- Breadboard and resistors

## Files in This Repository
- `TaskM1.cpp` – Final Arduino source code
- `Board_Diagram.png` – Circuit diagram
- `Serial_Monitor_Log.png` – Serial monitor output
- `Reflection_Report.pdf` – Reflection and documentation

## How to Run
1. Open Arduino IDE
2. Create a new sketch and paste contents of `TaskM1.cpp`
3. Connect the circuit as shown in the diagram
4. Upload the code to Arduino Uno
5. Open Serial Monitor at 9600 baud rate

## Author
Raghav Thaman
