# Automatic Room Lighting and Energy Conservation System

**CPE 301 – Embedded Systems Design**  
**Final Project Part 3**  
University of Nevada, Reno | Fall 2026

## Team Members

- Akshay Kalia
- Naman Sharma
- Shawn Alphonso

## Project Overview

This project demonstrates an automatic room lighting and energy conservation system using an Arduino Mega 2560. The system measures ambient light using a photoresistor and automatically controls an LED representing a room light.

The goal is to reduce unnecessary energy consumption by turning off artificial lighting when sufficient ambient light is available. Pulse-width modulation (PWM) adjusts the brightness of the main LED based on lighting conditions.

The system also includes manual lighting control, four operating states, dedicated pushbuttons, an LCD display, and a real-time clock for timestamped event logging.

## System Features

- Automatic lighting control based on ambient brightness.
- Adjustable LED brightness using hardware PWM.
- Manual lighting override.
- Four-state finite state machine.
- Interrupt-based START button.
- Register-level GPIO, ADC, UART, and I2C communication.
- LCD display showing system status and sensor readings.
- Periodic sensor data updates every 60 seconds.
- RTC timestamped Serial Monitor logging.
- Sensor fault detection and error recovery.

## Hardware Components

| Component | Quantity |
| :--- | :---: |
| Arduino Mega 2560 | 1 |
| Photoresistor (LDR) | 1 |
| White LED | 1 |
| Blue LED | 1 |
| Orange LED | 1 |
| Green LED | 1 |
| Red LED | 1 |
| Pushbuttons | 5 |
| 330 Ω resistors | 6 |
| 10 kΩ resistor | 1 |
| 10 kΩ potentiometer | 1 |
| 16×2 LCD display | 1 |
| DS1307 RTC Module V03 | 1 |
| Breadboards | 2 |
| Jumper wires | As needed |
| USB cable | 1 |

## System States

The system operates using four main states.

| State | Indicator LED | Description |
| :--- | :--- | :--- |
| OFF | Blue | System inactive and main light turned off. |
| IDLE | Orange | System monitors ambient light while the main light remains off. |
| ACTIVE | Green | Main white LED is on using automatic or manual control. |
| ERROR | Red | Sensor fault detected and main light safely turned off. |

## Button Controls

The five pushbuttons are arranged in the following order:

| Button | Arduino Pin | Function |
| :--- | :---: | :--- |
| START | D2 | Starts the system using an external interrupt. |
| OFF | D22 | Returns the system to the OFF state. |
| RESET | D23 | Clears the error and returns the system to IDLE. |
| MODE | D24 | Switches between automatic and manual modes. |
| MANUAL | D25 | Toggles the main light in manual mode. |

## Hardware Pin Connections

| Component | Arduino Pin |
| :--- | :---: |
| Photoresistor | A0 |
| White room-light LED | D9 |
| Blue OFF LED | D30 |
| Orange IDLE LED | D31 |
| Green ACTIVE LED | D32 |
| Red ERROR LED | D33 |
| START button | D2 |
| OFF button | D22 |
| RESET button | D23 |
| MODE button | D24 |
| MANUAL button | D25 |
| LCD RS | D11 |
| LCD Enable | D12 |
| LCD Data D4 | D4 |
| LCD Data D5 | D5 |
| LCD Data D6 | D6 |
| LCD Data D7 | D7 |
| RTC SDA | D20 |
| RTC SCL | D21 |

All components share a common ground and a 5V USB power supply.

## System Operation

### Automatic Mode

In automatic mode, the Arduino continuously monitors the photoresistor using its analog-to-digital converter (ADC).

- When ambient light decreases below the configured threshold, the system enters the ACTIVE state.
- The white LED turns on to represent the room light.
- PWM adjusts the brightness according to the sensor reading.
- When sufficient ambient light returns, the system enters IDLE and turns the main LED off.

Separate thresholds and timing intervals help prevent unnecessary switching and flickering.

### Manual Mode

The MODE button allows the user to switch between automatic and manual operation.

In manual mode, the MANUAL button turns the main LED on or off independently of normal ambient lighting conditions.

Sensor fault detection remains enabled during manual operation.

### Error Detection and Recovery

The system monitors the photoresistor for abnormal ADC readings.

When a possible sensor fault is detected:

1. The system enters the ERROR state.
2. The red indicator LED turns on.
3. The main white LED turns off.
4. The LCD displays a sensor error message.
5. The event is recorded in the Serial Monitor.

After restoring the sensor connection, pressing RESET allows the system to return to normal operation.

## LCD Display

The 16×2 LCD displays information including:

- Current operating state.
- Automatic or manual mode.
- Ambient light sensor reading.
- PWM brightness percentage.
- Sensor error messages.

Periodic sensor data updates occur every 60 seconds while the system is operating.

## RTC and Serial Monitor

The DS1307 Module V03 provides timestamps for system events through I2C communication.

The Serial Monitor records:

- START interrupt events.
- State transitions.
- Ambient light readings.
- PWM values.
- Automatic and manual mode changes.
- Sensor faults.
- System recovery events.

**Serial Monitor baud rate:** `9600`

## Register-Level Implementation

The project uses ATmega2560 hardware registers to implement:

- General-purpose input/output (GPIO).
- Analog-to-digital conversion (ADC).
- Universal asynchronous receiver-transmitter (UART).
- I2C communication.
- Timer-based PWM generation.

The final implementation avoids the following restricted Arduino functions:

- `pinMode()`
- `digitalRead()`
- `digitalWrite()`
- `analogRead()`
- `delay()`
- Arduino `Serial` library functions.

The permitted `attachInterrupt()` and `millis()` functions are used for interrupt handling and system timing.

Short AVR timing waits are used for LCD hardware communication.

## How to Run

1. Download `CPE301_Final_Project_V2.ino`.
2. Open the file in Arduino IDE.
3. Select **Arduino Mega or Mega 2560** under the board settings.
4. Select the appropriate communication port.
5. Connect all hardware according to the pin assignments.
6. Compile and upload the program.
7. Open the Serial Monitor at `9600` baud.
8. Press the START button to begin system operation.

## Project Demonstration

The demonstration video shows the completed physical circuit, system states, automatic lighting control, manual operation, and sensor fault detection.

**[Watch the Final Project Demonstration](https://drive.google.com/drive/folders/1Kix-MBiMU004XYExGzUUNCca5duZXNtm?usp=sharing)**

## Environmental and Energy Impact

### Energy Efficiency

Automatic lighting control reduces unnecessary lighting when sufficient daylight is available. PWM brightness adjustment also allows the light to operate below full output when appropriate.

### Design Safety

The prototype operates using a low-voltage 5V USB power supply. Current-limiting resistors protect the LEDs, and the ERROR state shuts off the main light when a possible sensor fault is detected.

### Affordability

The system uses commonly available and affordable electronic components.

### Sustainability

The breadboard-based design allows individual components to be repaired, replaced, and reused in future projects.

### Accessibility

Dedicated buttons, colored LED indicators, and LCD messages provide multiple ways for users to control and monitor the system.

## Project Limitations

- The prototype uses a single LED to represent room lighting.
- The system does not connect to household electrical wiring.
- The photoresistor measures light near the circuit and does not detect room occupancy.
- Sensor thresholds may require calibration under different lighting conditions.
- Actual energy savings were not measured during this project.

## Conclusion

The completed prototype demonstrated automatic lighting control, manual operation, four operating states, LCD output, sensor fault detection, and timestamped event logging.

This project allowed us to combine concepts from previous CPE 301 laboratory assignments into a complete embedded system with practical energy conservation applications.

---

**Developed by Akshay Kalia, Naman Sharma, and Shawn Alphonso.**

CPE 301 – Embedded Systems Design  
University of Nevada, Reno  
Fall 2026
