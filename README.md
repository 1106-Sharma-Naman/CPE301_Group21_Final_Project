Automatic Room Lighting and Energy Conservation System
CPE 301 – Embedded Systems Design
Final Project Part 3
University of Nevada, Reno
Fall 2026
Group Members
Akshay Kalia
Naman Sharma
Shawn Alphonso
Project Overview
This project demonstrates an automatic room lighting system using an Arduino Mega 2560. The system measures ambient light using a photoresistor and automatically controls an LED representing a room light.
The main goal is to reduce unnecessary energy consumption by turning off artificial lighting when sufficient ambient light is available. The system also adjusts the brightness of the main LED using pulse-width modulation (PWM).
A manual mode allows users to override automatic lighting control. The system includes four operating states, dedicated pushbuttons, LED indicators, an LCD display, and a real-time clock for timestamped event logging.
System Features
Automatic lighting control based on ambient brightness.
Adjustable LED brightness using hardware PWM.
Manual lighting override.
Four-state finite state machine.
Interrupt-based START button.
Register-level GPIO, ADC, UART, and I²C communication.
LCD display with system status and sensor readings.
Periodic sensor data updates every 60 seconds.
RTC timestamped Serial Monitor logging.
Sensor fault detection and error recovery.
Hardware Components
Component
Quantity
Arduino Mega 2560
1
Photoresistor (LDR)
1
White LED
1
Blue LED
1
Orange LED
1
Green LED
1
Red LED
1
Pushbuttons
5
330 Ω resistors
6
10 kΩ resistor
1
10 kΩ potentiometer
1
16×2 LCD display
1
DS1307 RTC Module V03
1
Breadboards
2
Jumper wires
As needed
USB cable
1
System States
State
Indicator LED
Description
OFF
Blue
System inactive and main light turned off.
IDLE
Orange
System monitors ambient light while the main light remains off.
ACTIVE
Green
Main white LED is on with automatic brightness adjustment or manual control.
ERROR
Red
Sensor fault detected. Main light is turned off until recovery.
Button Controls
Button
Arduino Pin
Function
START
D2
Starts the system using an external interrupt.
OFF
D22
Returns the system to the OFF state.
RESET
D23
Clears the error and returns the system to IDLE.
MODE
D24
Switches between automatic and manual modes.
MANUAL
D25
Toggles the main light in manual mode.
Hardware Pin Connections
Component
Arduino Pin
Photoresistor
A0
White room-light LED
D9
Blue OFF LED
D30
Orange IDLE LED
D31
Green ACTIVE LED
D32
Red ERROR LED
D33
START button
D2
OFF button
D22
RESET button
D23
MODE button
D24
MANUAL button
D25
LCD RS
D11
LCD Enable
D12
LCD Data D4
D4
LCD Data D5
D5
LCD Data D6
D6
LCD Data D7
D7
RTC SDA
D20
RTC SCL
D21
All components share a common ground and a 5V USB power supply.
Automatic Mode
In automatic mode, the Arduino continuously monitors the photoresistor through its analog-to-digital converter.
When the sensor reading falls below the configured threshold, the system enters the ACTIVE state and turns on the main white LED. PWM adjusts the brightness based on the amount of ambient light.
When sufficient ambient light returns, the system enters IDLE and turns the main LED off.
Separate thresholds and timing intervals are used to reduce unnecessary switching and flickering.
Manual Mode
The MODE button switches between automatic and manual operation.
In manual mode, the MANUAL button allows the user to turn the main LED on or off independently of normal ambient light conditions. Sensor fault detection remains enabled for safety.
Error Detection
The system monitors sensor readings for abnormal ADC values. When a possible sensor fault is detected, the system enters the ERROR state.
The red indicator LED turns on, the main light turns off, and the LCD displays a sensor error message. The event is also recorded in the Serial Monitor.
After restoring the sensor connection, the RESET button allows the system to return to normal operation.
LCD and Serial Monitor
The LCD displays the current operating state, operating mode, sensor reading, and PWM percentage.
The DS1307 real-time clock provides timestamps for system events. The Serial Monitor records state transitions, sensor readings, manual control events, and sensor faults.
The system provides periodic sensor data updates every 60 seconds.
Serial Monitor baud rate: 9600.
Register-Level Implementation
The program uses ATmega2560 hardware registers for GPIO, ADC, UART, I²C communication, and PWM generation.
The final implementation avoids the restricted Arduino functions:
pinMode()
digitalRead()
digitalWrite()
analogRead()
delay()
Arduino Serial library functions
The permitted attachInterrupt() and millis() functions are used for interrupt handling and system timing.
How to Run
Open CPE301_Final_Project_V2.ino in Arduino IDE.
Select Arduino Mega or Mega 2560 as the board.
Select the appropriate communication port.
Connect the circuit according to the pin assignments.
Verify and upload the program.
Open the Serial Monitor at 9600 baud.
Press START to begin system operation.
Project Demonstration
The demonstration video shows the physical circuit, operating states, automatic lighting control, manual mode, and sensor fault detection.
Watch the Final Project Demonstration
Environmental and Energy Benefits
The system demonstrates how automatic lighting control can reduce unnecessary electricity usage. Turning off lights when sufficient daylight is available and adjusting brightness when full output is unnecessary can improve energy efficiency.
The prototype uses affordable, reusable electronic components and operates at a low voltage. Its modular construction allows individual components to be repaired or replaced.
Project Limitations
The prototype uses a single LED to represent room lighting and does not control household electrical wiring.
The photoresistor measures light near the circuit and does not detect room occupancy. Sensor thresholds may require calibration under different environmental conditions.
Actual energy savings were not measured during this project.
Conclusion
The completed prototype demonstrated automatic lighting control, manual operation, four operating states, LCD output, and timestamped event logging.
This project allowed us to combine concepts from previous CPE 301 laboratory assignments into a complete embedded system with practical energy conservation applications.
