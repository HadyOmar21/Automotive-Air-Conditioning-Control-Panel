# Detailed Design Document

| **Author** | `Alyeldin Daoud - Hady Omar - Mostafa Gamal` |
|:---|:---|
| **Status** | `Final Submission` |
| **Version** | `1.0` |
| **Date** | `16/12/2026` |

## Introduction

This document presents the final detailed design of the **Automotive-Air-Conditioning-Control-Panel**, developed for the Embedded System Design & Development coursework (KH5023FTE). It records the completed system's purpose, scope, software architecture, functional behaviour, implementation modules, hardware interfaces, source files, configuration values, and verification results. The prototype has been assembled, brought into successful operation, and tested against the project's documented test cases.

The assessment brief describes an automotive air-conditioning control panel with a temperature input, user temperature setting, LCD display, non-volatile storage, and bidirectional fan control. The submitted implementation realises these functions using an LM35 analogue temperature sensor, a 4×4 matrix keypad, a 16×2 I²C LCD, the ATmega328P's internal EEPROM, and one DC fan/motor controlled through an L298N H-bridge.

### Purpose

The purpose of the system is to provide an embedded controller that:

- Measures the sensed temperature using an LM35 sensor.
- Allows the user to enter and save a required temperature using the keypad.
- Compares the measured temperature with the saved setpoint and selects a fan operating mode.
- Drives the fan in one of two directions, with a selectable speed level.
- Provides Normal and ECO operating modes.
- Displays the temperature, setpoint, operating mode, and fan speed on the LCD.
- Stores the setpoint in non-volatile memory so that it can be restored after a restart.
- Detects abnormal temperature-sensor readings and stops the fan when a fault is confirmed.
- Sends status and diagnostic messages through UART for monitoring.

### Scope

The scope of this document is the hardware/software design implemented by the supplied project source files. It covers the ATmega328P-based controller, its peripheral drivers, the user interface, temperature acquisition, setpoint storage, climate decision logic, and motor control.

The implemented prototype controls **one DC fan/motor** through bridge B of an L298N driver. The software labels the two fan directions as `HEAT` and `COOL`; these labels indicate the selected direction/control mode. The source does not implement a compressor, refrigerant circuit, heating element, cabin damper, or closed-loop control of actual heating/cooling equipment. Therefore, this project is a fan-control demonstrator for an automotive climate-control panel, not a complete vehicle air-conditioning system.

The design described here is the completed and tested prototype. The assembled system was operated using the stated physical connections and power arrangement, and all 51 scenarios in the project's test-case specification were completed successfully. The verification scope and results are recorded in the **Verification and Test Results** section.

## Architectural Overview

The application is organised as a main application loop supported by peripheral and device-driver modules. The application coordinates the temperature sensor, keypad, LCD, EEPROM, motor driver, status LED, and UART. Lower-level modules provide access to the ATmega328P peripherals and I/O registers.

The implementation is register-level: it accesses AVR registers for ADC, GPIO, Timer1 PWM, TWI/I²C, EEPROM, and USART operation. It does not use Arduino `pinMode()`, `digitalWrite()`, `analogRead()`, or other Arduino framework calls in the supplied source.

### Software Architecture

```plantuml
@startuml
skinparam componentStyle rectangle

package "Application Layer" {
  [main.ino\nClimate control loop] as APP
}

package "Device Drivers" {
  [LM35 driver\nlm35.ino] as LM35
  [Keypad driver\nkeypad.ino] as KEYPAD
  [LCD driver\nlcd_i2c.ino] as LCD
  [DC motor driver\ndc_motor.ino] as MOTOR
}

package "Peripheral / HAL Drivers" {
  [ADC driver] as ADC
  [GPIO HAL] as GPIO
  [I2C / TWI driver] as I2C
  [PWM driver] as PWM
  [EEPROM driver] as EEPROM
  [UART driver] as UART
}

node "ATmega328P / Arduino Uno" {
  [ADC peripheral] as HWADC
  [GPIO ports B, C, D] as HWGPIO
  [TWI peripheral] as HWI2C
  [Timer1 / OC1A] as HWPWM
  [Internal EEPROM] as HWEEPROM
  [USART0] as HWUART
}

APP --> LM35
APP --> KEYPAD
APP --> LCD
APP --> MOTOR
APP --> EEPROM
APP --> UART
APP --> GPIO

LM35 --> ADC
KEYPAD --> GPIO
LCD --> I2C
MOTOR --> GPIO
MOTOR --> PWM

ADC --> HWADC
GPIO --> HWGPIO
I2C --> HWI2C
PWM --> HWPWM
EEPROM --> HWEEPROM
UART --> HWUART

@enduml
```

**Architecture notes:**

- `main.ino` is the application entry point. It initialises the drivers, loads the saved setpoint, and executes the continuous control loop.
- The LM35 driver obtains ADC samples and converts the averaged result into temperature in tenths of a degree Celsius.
- The keypad driver scans the 4×4 matrix and debounces key events before they are passed to the application.
- The LCD driver sends display commands and data over the I²C/TWI bus through the LCD's I²C expander.
- The DC motor driver controls the L298N direction inputs and the PWM enable signal.
- The EEPROM driver reads and writes the ATmega328P's internal EEPROM.
- The peripheral drivers directly configure and access the corresponding AVR hardware registers.

### Hardware Architecture and Interfaces

The following table records the connections stated for the prototype and the pin assignments specified in `main.ino` and the driver/configuration files.

| Component / signal | Controller connection | Function |
|---|---|---|
| LM35 analogue output | A0 / ADC0 | Temperature measurement input. A 10 kΩ pull-down resistor from the temperature input to GND is used to make a disconnected sensor input tend towards a low ADC reading. |
| LCD SDA / SCL | ATmega328P hardware TWI/I²C (Arduino Uno A4/SDA and A5/SCL) | Communication with the 16×2 LCD through its I²C expander. The configured 7-bit LCD address is `0x27`. |
| Keypad row 1 | D4 | Matrix keypad row output. |
| Keypad row 2 | D6 | Matrix keypad row output. |
| Keypad row 3 | D7 | Matrix keypad row output. |
| Keypad row 4 | A1 / PC1 | Matrix keypad row output. |
| Keypad column 1 | D8 / PB0 | Matrix keypad input with internal pull-up. |
| Keypad column 2 | D12 / PB4 | Matrix keypad input with internal pull-up. |
| Keypad column 3 | D10 / PB2 | Matrix keypad input with internal pull-up. |
| Keypad column 4 | D11 / PB3 | Matrix keypad input with internal pull-up. |
| L298N IN3 | D2 / PD2 | Motor direction input 1. |
| L298N IN4 | D3 / PD3 | Motor direction input 2. |
| L298N ENB | D9 / PB1 / OC1A | PWM enable signal for L298N bridge B. |
| Status LED | A2 / PC2 | Indicates an active fan-control state and is also asserted while a sensor fault is pending or confirmed. It is not exclusively a fault LED. |
| UART | ATmega328P USART0 | Serial Monitor diagnostics at 9600 baud, 8 data bits, no parity, and 1 stop bit. |

The supplied hardware arrangement uses a 9 V battery to power the Arduino board and a separate four-cell 1.5 V battery pack (nominally 6 V) for the motor supply through the motor-driver circuit. The sensor-input pull-down is described as 10 kΩ. The software configures the ADC to use AVcc as its reference and assumes a nominal 5,000 mV reference.

**Power and wiring assumption:** the Arduino/controller ground and the motor-driver/motor-supply ground must share a common reference so that the L298N input and PWM signals are interpreted correctly. The motor battery is intended to supply the motor-driver motor-supply input, not an Arduino GPIO pin. The exact connection point used to feed the Arduino from the 9 V battery is not specified in the source files.

### Assumptions & Constraints

#### Design assumptions

1. The target controller is an ATmega328P-based Arduino Uno operating with a 16 MHz clock.
2. The ADC reference is AVcc, nominally 5 V, and the LM35 output is connected to ADC channel 0 (A0).
3. The LM35 produces approximately 10 mV per degree Celsius. The software expresses the calculated temperature in tenths of a degree Celsius.
4. The keypad is a 4-row by 4-column matrix with the key layout implemented in `keypad.ino`.
5. The LCD is a 16-column by 2-row HD44780-compatible display connected through a PCF8574-style I²C expander at address `0x27`.
6. A single fan/motor is connected to L298N bridge B. The driver uses IN3, IN4, and ENB; the motor is powered from the separate nominal 6 V supply described for the prototype.
7. A common ground is present between the controller and motor-driver supplies.
8. The internal EEPROM of the ATmega328P is available for storing the setpoint and a validity marker.
9. The code's sensor-fault temperature limits (5.0°C to 150.0°C) are software plausibility limits. They are not a statement of the complete physical operating range of the LM35.

#### Constraints and implementation limitations

- Only one motor is supported by the current motor driver configuration: `DC_MOTOR_B` (motor ID 0).
- The application supports setpoints from 0°C to 99°C, entered as one or two decimal digits. The keypad code does not implement separate increment/decrement buttons.
- Keys `C` and `D` select ECO and Normal modes respectively. Keys `#` and `*` save and clear a pending numeric entry. The application does not assign a function to keypad keys `A` and `B`.
- The climate-control direction labels are application states. The prototype does not contain separate heating and cooling actuators.
- The sensor is sampled on a one-second update interval for the reported temperature. The ADC acquisition routine takes 32 samples after discarding an initial conversion.
- The application uses polling and delay-based timing rather than an RTOS or hardware scheduler.
- Several low-level routines wait on peripheral status flags in blocking loops. The supplied implementation does not provide general-purpose timeouts for ADC conversion, I²C flag waits, EEPROM readiness, or UART transmit/receive waits. A peripheral or bus that never reaches the expected state can therefore block execution.
- The keypad scanner returns the first detected key in its scan order. Multi-key rollover/ghost-key handling is not implemented.
- LCD initialisation failure is reported over UART and suppresses subsequent LCD updates; the main control loop continues. The I²C low-level wait itself is blocking.
- The implementation does not include a watchdog-based recovery mechanism, a dedicated motor-current measurement, or a motor-speed feedback sensor.
- The assessment brief's illustrative RTC and external EEPROM blocks are not implemented in the submitted code. The current temperature sensor is analogue, and the setpoint is stored in internal MCU EEPROM.

#### Main application flow

```plantuml
@startuml
start
:Initialise UART, ADC, LM35, I2C,
keypad, status LED and motor driver;
:Read setpoint and validate EEPROM marker/value;
if (EEPROM data valid?) then (yes)
  :Use stored setpoint;
else (no)
  :Load default setpoint (22 C);
  :Write default setpoint and validity marker;
endif
:Initialise LCD and print startup status;
:Read initial temperature;
while (Controller running) is (yes)
  :Scan and debounce keypad;
  if (Numeric key?) then (yes)
    :Add digit if fewer than two digits entered;
  else (no)
    if (C or D?) then (yes)
      :Select ECO or Normal mode;
      :Clear pending numeric entry;
    else (no)
      if (* pressed?) then (yes)
        :Clear pending numeric entry;
      else (no)
        if (# pressed and digits entered?) then (yes)
          :Save setpoint to EEPROM;
        endif
      endif
    endif
  endif
  :Wait 20 ms and update software timers;
  if (One-second temperature update due?) then (yes)
    :Read and average 32 ADC samples;
    :Update last valid temperature;
  endif
  :Check raw ADC and filtered sensor values;
  if (Sensor fault confirmed?) then (yes)
    :Stop fan and show sensor error;
  else (no)
    :Select STOP, HEAT or COOL;
    :Select speed and apply ECO scaling;
    :Apply direction/speed to motor driver;
  endif
  :Send UART status when temperature updates;
  :Refresh LCD every 250 ms when LCD is available;
endwhile (no)
stop
@enduml
```

## Functional Description

This section describes the runtime behaviour of the controller as implemented in `main.ino` and the supporting drivers.

### 1. System Initialisation

At startup, the application initialises the UART, ADC, LM35 driver, I²C/TWI interface, keypad, status LED, and DC motor driver. The motor driver is initialised in a stopped state with its PWM output disabled.

The application then reads the saved setpoint from internal EEPROM. EEPROM address 0 contains the validity marker (`0xA5`) and address 1 contains the setpoint. If the marker is incorrect or the stored setpoint is greater than 99, the application loads the default setpoint of 22°C and writes the default value and marker to EEPROM.

The LCD is then initialised. If it is available, the controller displays `CABIN CLIMATE` and `Starting system`. If it is not found, the application sends `ERROR: LCD NOT FOUND` through UART and continues without LCD refreshes. A ready message and keypad-operation instructions are also sent over UART.

### 2. Temperature Acquisition

The LM35 is connected to ADC channel 0. The ADC uses AVcc as its voltage reference, a prescaler of 128, and a 10-bit conversion result. The LM35 driver discards an initial conversion, collects 32 samples, calculates a rounded average, and records the minimum-to-maximum sample spread.

The driver converts the averaged ADC value into millivolts using the configured 5,000 mV reference. Since the LM35 produces approximately 10 mV per degree Celsius, the resulting millivolt value is used as the temperature in tenths of a degree Celsius. For example, a reported value of 253 represents 25.3°C.

The main application requests a new averaged temperature every 1,000 ms. The last valid temperature is retained for display so that an invalid reading does not immediately replace the last valid display value.

### 3. Setpoint Entry and Keypad Operation

The 4×4 keypad uses the following key map:

| | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---:|---:|---:|---:|
| Row 1 | `1` | `2` | `3` | `A` |
| Row 2 | `4` | `5` | `6` | `B` |
| Row 3 | `7` | `8` | `9` | `C` |
| Row 4 | `*` | `0` | `#` | `D` |

A key event is reported only after the raw key remains stable for the configured debounce interval. A stable release is required before the same key can generate another event.

| Key | Application behaviour |
|---|---|
| `0`–`9` | Adds a decimal digit to the pending setpoint entry, provided fewer than two digits have already been entered. |
| `#` | Saves the entered value if at least one digit has been entered. Values from 0 to 99 are accepted. The value is written to EEPROM and a confirmation is sent over UART. |
| `*` | Clears the pending numeric entry without changing the saved setpoint. |
| `C` | Selects ECO mode and clears any pending numeric entry. |
| `D` | Selects Normal mode and clears any pending numeric entry. |
| `A`, `B` | No application action is assigned in the current implementation. |

After a save attempt, the pending numeric entry is cleared. A `#` event without a pending digit is ignored. Since the application accepts a maximum of two decimal digits, the user-entry path naturally limits the value to 0–99.

### 4. Setpoint Persistence

The setpoint is saved in the ATmega328P's internal EEPROM:

| EEPROM address | Stored data | Purpose |
|---:|---|---|
| 0 | `0xA5` | Validity marker indicating that the setpoint data has been initialised. |
| 1 | 0–99 | Last saved temperature setpoint in degrees Celsius. |

On startup, the application checks both the marker and the setpoint range. If either check fails, the default setpoint (22°C) is restored and written to EEPROM. The EEPROM driver waits for a previous write to finish and skips a write when the stored byte already equals the requested value.

### 5. Climate Mode and Fan Direction

The application compares the latest temperature (in tenths of a degree Celsius) with the setpoint. A deadband of 0.5°C is applied:

- **HEAT / clockwise:** selected when the measured temperature is more than 0.5°C below the setpoint.
- **COOL / counter-clockwise:** selected when the measured temperature is more than 0.5°C above the setpoint.
- **STOP:** selected when the measured temperature is within the 0.5°C deadband around the setpoint, including the deadband boundaries as evaluated by the implementation's strict comparisons.

This naming describes the controller's selected fan direction. The current hardware has one reversible motor; it does not contain a dedicated heating or cooling unit.

### 6. Fan Speed Selection and ECO Mode

In Normal mode, fan speed is selected from the absolute difference between the measured temperature and the setpoint:

| Temperature difference | Normal speed command |
|---|---:|
| Greater than 6.0°C | 100% (HIGH) |
| Greater than 3.0°C and up to 6.0°C | 80% (MEDIUM) |
| Less than 2.0°C | 60% (LOW) |
| From 2.0°C to 3.0°C inclusive | Retains MEDIUM if the previous normal speed was at least 80%; otherwise uses LOW. |

The 2.0°C–3.0°C interval provides hysteresis between LOW and MEDIUM speed selection. The comparisons in the source use strict greater-than/less-than tests, so exact threshold values follow the retained-state branch shown above.

In ECO mode, the selected Normal speed is scaled to 75%, with integer rounding:

| Selected Normal speed | ECO speed command |
|---:|---:|
| 60% | 45% |
| 80% | 60% |
| 100% | 75% |

The speed percentage is converted into an 8-bit PWM duty command by the motor driver. The conversion is rounded and input speeds above 100% are clamped to 100%.

### 7. Motor Control and Direction Changes

The motor is connected to L298N bridge B. IN3 and IN4 select the direction, and ENB receives the PWM enable signal from Timer1 channel OC1A (Arduino D9).

| Motor state | IN3 (D2) | IN4 (D3) | ENB/PWM |
|---|---|---|---|
| Clockwise | HIGH | LOW | Requested duty cycle |
| Counter-clockwise | LOW | HIGH | Requested duty cycle |
| Stopped | HIGH | HIGH | 0% / disabled |

On a new start or direction reversal, the driver first disables PWM, selects the requested direction, applies a 100% startup boost for 250 ms, and then applies the requested speed. If the motor is already running in the same direction, the driver updates the PWM duty directly without repeating the startup boost. A request for 0% speed stops the motor.

When the application changes from a running HEAT state to a running COOL state, or vice versa, it stops the motor and waits for the configured 1,000 ms direction dead time before starting in the new direction. The motor driver also disables PWM before changing its direction pins.

### 8. Sensor-Fault Detection and Recovery

The software checks the sensor using the raw ADC reading and the statistics from the most recent averaged LM35 acquisition. A fault condition is indicated by one or more of the following:

- The latest averaged ADC value is at or below 10.
- The latest averaged ADC value is at or above 1021.
- The spread between the 32 samples is greater than 25 ADC counts.
- The calculated temperature is below 5.0°C or above 150.0°C.
- A newly read raw ADC value is at or below 10 or at or above 1021.

The application accumulates a fault timer using its 20 ms loop interval. When the fault has persisted for the configured 3,000 ms confirmation period, the fault is confirmed. While a fault is pending, the previous climate output is retained. Once the fault is confirmed, the climate state is set to STOP and the motor is stopped.

When the checked values return to the acceptable range, the fault timer and confirmation state are cleared and normal climate control can resume. The 10 kΩ pull-down described for the sensor input supports detection of a disconnected sensor by making the input tend towards a low ADC value.

The status LED is set HIGH while the fan is commanded to operate and also while a sensor fault is pending. It is therefore a status indicator shared by these conditions, rather than a fault-only indicator.

### 9. LCD and UART Status Reporting

The LCD driver communicates with a 16×2 display through an I²C expander. The I²C bus is configured for 100 kHz and the LCD address is `0x27`.

When the LCD is available, the application refreshes it every 250 ms. During normal operation, the first row shows the most recent valid temperature and the setpoint. The second row shows either the pending setpoint-entry prompt or the climate mode, operation mode (`E` for ECO or `N` for Normal), and fan speed. When a sensor fault is confirmed, the LCD shows `SENSOR ERROR` and `CHECK SENSOR`.

UART is configured for 9600 baud, 8 data bits, no parity, and 1 stop bit. It is used for startup messages, mode changes, setpoint save/rejection messages, LCD-not-found reporting, and a periodic status line whenever a new temperature sample is available. The status line includes temperature, setpoint, averaged ADC value, fan mode, operation mode, speed, and sensor state (`OK`, `PENDING`, or `FAULT`).

The UART driver provides receive functions, but the current application uses UART for transmission and diagnostics only; no serial command interface is implemented in `main.ino`.

## Verification and Test Results

The completed Cabin Climate Controller was tested on the assembled hardware using the 51 test scenarios documented in `Embedded_Systems_Project_Test_Cases.robot`. **All 51 test scenarios passed.** Testing covered normal operation, boundary conditions, invalid inputs, fault handling, recovery behaviour, and peripheral interfaces.

The test scenarios were organised into the following functional groups:

| Test area | Verification coverage | Result |
|---|---|---|
| Startup and EEPROM | First startup, default setpoint loading, valid and corrupted EEPROM data, setpoint persistence after a power cycle, and EEPROM boundary behaviour. | PASS |
| Keypad and user settings | Key mapping, one- and two-digit entries, minimum and maximum setpoints, ignored extra digits, clear/save behaviour, mode selection, debounce, and unassigned keys. | PASS |
| Temperature acquisition | LM35 conversion, 32-sample averaging, normal signal variation, ADC limits, and temperature plausibility boundaries. | PASS |
| Climate-control logic | HEAT/COOL/STOP selection, deadband boundaries, LOW/MEDIUM/HIGH speed selection, speed hysteresis, and ECO scaling. | PASS |
| Motor control | Start-up boost, PWM duty changes, stopping, same-direction updates, direction reversal, and reversal delay. | PASS |
| Sensor-fault handling | Low/high ADC faults, sample-spread faults, brief and persistent disconnection, invalid readings at startup, fault confirmation, and recovery. | PASS |
| LCD and I²C | Display content, line clearing, cursor and line-length boundaries, device acknowledgement failure, and LCD initialisation failure handling. | PASS |
| UART and peripheral boundaries | Startup/status messages, UART formatting boundaries, ADC channel validation, PWM endpoints/unsupported channels, and motor-driver argument validation. | PASS |
| Power arrangement | Operation with the Arduino supplied from the 9 V battery and the motor driver supplied from the separate nominal 6 V battery pack, with a common ground reference. | PASS |

The test-case document is written in Robot Framework test-case format and describes the arrange, act, and assert procedure for each scenario. The results above record the successful testing of those scenarios on the working prototype; they do not imply that the hardware tests were executed by an unattended automated Robot Framework runner.

## Implementation of the Module

The project is implemented as a set of small drivers with header declarations and source definitions. `main.ino` contains the application state and coordinates the modules. The supporting modules isolate peripheral access and device-specific operations.

### Application Module

**`main.ino`** owns the primary control flow and application state. It is responsible for:

- Initialising all drivers.
- Validating and loading the stored temperature setpoint.
- Processing keypad events and changing the setpoint or operation mode.
- Scheduling temperature and LCD updates using software counters.
- Evaluating sensor-fault conditions.
- Selecting climate direction and fan speed.
- Calling the motor driver only when the climate mode or speed changes.
- Updating UART and LCD status information.

### ADC and Temperature Sensor Modules

**`adc.ino` / `adc.h`** configure the ADC and provide a channel-read function. The current implementation supports ADC channels 0 to 5 and returns zero for a channel argument greater than 5.

**`lm35.ino` / `lm35.h`** implement LM35 initialisation, sample averaging, ADC spread calculation, voltage conversion, and temperature reporting. The driver exposes the most recent averaged ADC value, ADC spread, and calculated voltage for the application-level fault checks and diagnostics.

### GPIO and Keypad Modules

**`hal_gpio.ino` / `hal_gpio.h`** provide generic digital pin direction, write, read, toggle, and initialisation functions for ports B, C, and D. Input initialisation with a HIGH logic value enables the AVR internal pull-up.

**`keypad.ino` / `keypad.h`** implement the 4×4 matrix scan and key-event debounce logic. Rows are driven as outputs and columns are inputs with pull-ups. A pressed key is detected when the corresponding column reads LOW while its row is selected LOW.

### I²C and LCD Modules

**`i2c.ino` / `i2c.h`** initialise the ATmega328P TWI peripheral and implement START, address transmission, byte write, byte read, and STOP operations. The driver reports START, address acknowledgement, and data acknowledgement status.

**`lcd_i2c.ino` / `lcd_i2c.h`** implement the LCD interface over the I²C expander. The driver sends 4-bit LCD data, initialises the HD44780-compatible display, positions the cursor, writes characters/strings/complete lines, clears the display, and controls the backlight.

### EEPROM Module

**`eeprom.ino` / `eeprom.h`** provide byte-level read, write, and update operations for the ATmega328P internal EEPROM. The driver checks the address against its configured 1,024-byte capacity, waits for an ongoing write to complete, and avoids rewriting a byte when its value is unchanged.

### PWM and DC Motor Modules

**`pwm.ino` / `pwm.h`** configure Timer1 channel OC1A for 8-bit Fast PWM with a prescaler of 8. The resulting configured PWM frequency is approximately 7.8125 kHz. The driver handles 0% and 100% duty as special cases and uses the output compare register for intermediate duty values.

**`dc_motor.ino` / `dc_motor.h`** configure the two L298N direction pins and the PWM enable channel. They validate the motor ID and direction, translate a percentage speed into an 8-bit duty value, apply the startup boost, stop the motor, and maintain the driver's current active-direction state.

### UART Module

**`uart.ino` / `uart.h`** configure USART0 and provide character, string, unsigned-integer transmission, and receive-status/read functions. The application uses the transmit functions to provide diagnostics and periodic status output.

## Integration and Configuration

### Static Files

The submitted source directory contains the following files. Header files provide declarations and shared definitions; `.ino` files contain the corresponding implementations or application entry point.

| File name | Contents |
|---|---|
| `main.ino` | Application entry point, system initialisation, keypad handling, setpoint management, temperature/fault checks, climate decision logic, motor requests, LCD updates, and UART reporting. |
| `project_config.h` | Central compile-time configuration values for clock, ADC, LM35, I²C, LCD, setpoint, EEPROM addresses, timing, sensor-fault limits, climate thresholds, speed levels, ECO scaling, and motor PWM channel. |
| `adc.h` | ADC driver function declarations. |
| `adc.ino` | ADC initialisation and ADC channel conversion/read implementation. |
| `hal_gpio.h` | GPIO logic, direction, port/pin enumerations, pin configuration structure, and GPIO function declarations. |
| `hal_gpio.ino` | Register-level GPIO direction, read, write, toggle, and initialisation implementation. |
| `i2c.h` | I²C status enumeration and TWI driver function declarations. |
| `i2c.ino` | TWI initialisation and START, address, byte read/write, and STOP operations. |
| `lm35.h` | LM35 driver declarations and accessors for the last ADC, voltage, and ADC spread values. |
| `lm35.ino` | LM35 ADC sampling, averaging, voltage conversion, and temperature calculation. |
| `keypad.h` | Keypad dimensions, keypad structure, and keypad function declarations. |
| `keypad.ino` | 4×4 keypad scanning, key mapping, debounce, and press-event generation. |
| `lcd_i2c.h` | LCD-over-I²C interface function declarations. |
| `lcd_i2c.ino` | I²C expander writes, LCD 4-bit initialisation, command/data writes, cursor, line, clear, and backlight functions. |
| `eeprom.h` | Internal EEPROM byte read/write/update declarations. |
| `eeprom.ino` | Internal EEPROM access, address validation, write readiness, and write-if-different behaviour. |
| `pwm.h` | PWM channel identifiers, PWM mode enumeration, and PWM function declarations. |
| `pwm.ino` | Timer1 OC1A configuration and PWM duty-cycle control. |
| `dc_motor.h` | Motor ID, direction enumeration, and DC motor interface declarations. |
| `dc_motor.ino` | L298N bridge B direction and speed control, startup boost, stop behaviour, and PWM percentage conversion. |
| `uart.h` | UART function declarations and default CPU clock definition when not already provided. |
| `uart.ino` | USART0 initialisation and serial transmit/receive helper implementation. |

### Include Structure

The application includes the interfaces it uses directly. Device drivers include the lower-level interfaces needed to access their hardware. The following diagram shows the principal include dependencies in the submitted source.

```plantuml
@startuml
skinparam componentStyle rectangle

package "Application" {
  [main.ino] as MAIN
}

package "Sensor" {
  [lm35.ino] as LM35
  [lm35.h] as LM35H
}

package "User Interface" {
  [keypad.ino] as KEYPAD
  [keypad.h] as KEYPADH
  [lcd_i2c.ino] as LCD
  [lcd_i2c.h] as LCDH
}

package "Actuator" {
  [dc_motor.ino] as MOTOR
  [dc_motor.h] as MOTORH
  [pwm.ino] as PWM
  [pwm.h] as PWMH
}

package "Peripheral Drivers" {
  [adc.ino] as ADC
  [adc.h] as ADCH
  [hal_gpio.ino] as GPIO
  [hal_gpio.h] as GPIOH
  [i2c.ino] as I2C
  [i2c.h] as I2CH
  [eeprom.ino] as EEPROM
  [eeprom.h] as EEPROMH
  [uart.ino] as UART
  [uart.h] as UARTH
}

[project_config.h] as CONFIG

MAIN ..> CONFIG : includes
MAIN ..> ADCH
MAIN ..> GPIOH
MAIN ..> I2CH
MAIN ..> LM35H
MAIN ..> KEYPADH
MAIN ..> LCDH
MAIN ..> EEPROMH
MAIN ..> MOTORH
MAIN ..> UARTH

LM35 ..> LM35H : includes
LM35 ..> ADCH
LM35 ..> CONFIG
KEYPAD ..> KEYPADH : includes
KEYPAD ..> GPIOH
KEYPAD ..> CONFIG
LCD ..> LCDH : includes
LCD ..> I2CH
LCD ..> CONFIG
MOTOR ..> MOTORH : includes
MOTOR ..> GPIOH
MOTOR ..> PWMH
MOTOR ..> CONFIG
PWM ..> PWMH : includes
PWM ..> CONFIG
ADC ..> ADCH : includes
GPIO ..> GPIOH : includes
I2C ..> I2CH : includes
EEPROM ..> EEPROMH : includes
UART ..> UARTH : includes

@enduml
```

`project_config.h` is the shared configuration header. The `.ino` implementation files include their corresponding interface headers, and several device drivers also include the GPIO, ADC, PWM, I²C, or configuration interfaces required for their operation.

### Configuration

The table below lists the main compile-time values found in `project_config.h` and the related driver files. Values described as fixed in a driver are not exposed as run-time user settings.

| Name | Value range / configured value | Description |
|---|---|---|
| `F_CPU` | `16,000,000 Hz` | ATmega328P clock used in peripheral timing calculations and delay functions. |
| `ADC_REFERENCE_MV` | `5,000 mV` | Nominal AVcc ADC reference used for converting ADC counts into millivolts. |
| `LM35_ADC_CHANNEL` | `0` (ADC0 / A0) | ADC channel connected to the LM35 output. |
| `LM35_AVERAGE_SAMPLES` | `32` samples | Number of ADC samples used for the averaged temperature calculation, after an initial conversion is discarded. |
| `I2C_CLOCK_HZ` | `100,000 Hz` | Standard-mode I²C/TWI clock. |
| `LCD_I2C_ADDRESS` | `0x27` | Configured 7-bit address of the LCD I²C expander. |
| `LCD_COLUMNS` | `16` | LCD display width. |
| `LCD_ROWS` | `2` | LCD display height. |
| `SETPOINT_DEFAULT_C` | `22°C` | Setpoint loaded when EEPROM data is not valid. |
| `SETPOINT_MIN_C` | `0°C` | Minimum allowed setpoint. |
| `SETPOINT_MAX_C` | `99°C` | Maximum allowed setpoint. |
| `EEPROM_MAGIC_ADDRESS` | `0` | Internal EEPROM address for the validity marker. |
| `EEPROM_SETPOINT_ADDRESS` | `1` | Internal EEPROM address for the saved setpoint. |
| `EEPROM_MAGIC_VALUE` | `0xA5` | Marker used to identify initialised setpoint data. |
| `TEMP_UPDATE_INTERVAL_MS` | `1,000 ms` | Interval between averaged temperature updates in the main loop. |
| `LCD_UPDATE_INTERVAL_MS` | `250 ms` | Minimum software interval between LCD refreshes when the LCD is available. |
| `KEYPAD_DEBOUNCE_MS` | `40 ms` | Required stable duration for a keypad event. |
| `KEYPAD_SAMPLE_INTERVAL_MS` | `20 ms` | Main-loop keypad sampling interval and software timer increment. |
| `KEYPAD_DEBOUNCE_SAMPLES` | `2` samples | Number of stable scan observations calculated from the debounce and sample intervals. |
| `MOTOR_DIRECTION_DEADTIME_MS` | `1,000 ms` | Delay between stopping a running motor and starting in the opposite direction. |
| `MOTOR_STARTUP_BOOST_MS` | `250 ms` | Duration of the full-duty startup boost on a new motor start or reversal. |
| `SENSOR_FAULT_ADC_LOW` | `0–10` ADC counts | Low ADC threshold used to detect an abnormal sensor input. |
| `SENSOR_FAULT_ADC_HIGH` | `1021–1023` ADC counts | High ADC threshold used to detect an abnormal sensor input. |
| `SENSOR_FAULT_MAX_ADC_SPREAD` | `25` counts maximum | A sample spread greater than this value is considered abnormal. |
| `SENSOR_FAULT_MIN_TEMP_X10` | `50` (5.0°C) | Lower software plausibility limit for the measured temperature. |
| `SENSOR_FAULT_MAX_TEMP_X10` | `1500` (150.0°C) | Upper software plausibility limit for the measured temperature. |
| `SENSOR_FAULT_CONFIRM_MS` | `3,000 ms` | Required fault persistence period before the application confirms a sensor fault and stops the fan, subject to the fault-confirmation conditions in `main.ino`. |
| `CLIMATE_DEADBAND_X10` | `5` (0.5°C) | Temperature deadband around the setpoint in which the fan is stopped. |
| `CLIMATE_DELTA_LOW_THRESHOLD_X10` | `20` (2.0°C) | Lower speed hysteresis threshold. |
| `CLIMATE_DELTA_MEDIUM_THRESHOLD_X10` | `30` (3.0°C) | Threshold above which MEDIUM speed is selected. |
| `CLIMATE_DELTA_HIGH_THRESHOLD_X10` | `60` (6.0°C) | Threshold above which HIGH speed is selected. |
| `CLIMATE_SPEED_LOW_PERCENT` | `60%` | Normal-mode LOW fan-speed command. |
| `CLIMATE_SPEED_MEDIUM_PERCENT` | `80%` | Normal-mode MEDIUM fan-speed command. |
| `CLIMATE_SPEED_HIGH_PERCENT` | `100%` | Normal-mode HIGH fan-speed command. |
| `ECO_POWER_PERCENT` | `75%` | Scaling factor applied to the selected Normal-mode speed in ECO mode. |
| `MOTOR_B_PWM_CHANNEL` | `2` (`PWM2_CH`) | PWM driver channel mapped to Timer1 OC1A / Arduino D9 / L298N ENB. |
| PWM Timer1 mode | 8-bit Fast PWM, prescaler 8 | Driver configuration giving approximately 7.8125 kHz PWM frequency at 16 MHz CPU clock. |
| `UART_BAUD_RATE` | `9600 baud` (defined) | Baud-rate constant declared in `project_config.h`. `Uart_Init()` currently passes the literal value `9600` to `Uart_SetBaudRate()` rather than using this macro. |
| `UART_REPORT_INTERVAL_MS` | `1,000 ms` (defined) | UART report interval constant declared in `project_config.h`; the application currently emits the status line when its one-second temperature update occurs rather than referencing this macro directly. |
| UART frame format | `9600 baud`, 8-N-1 | Actual UART frame configured by `Uart_Init()`: transmitter/receiver enabled, 8 data bits, no parity, one stop bit. |

The keypad layout, GPIO pin assignments, motor direction pin states, LCD expander bit mapping, and UART baud-rate selection are fixed in the relevant source files rather than exposed as adjustable entries in `project_config.h`.

### Build and Integration Notes

The submitted source tree contains the implementation and header files listed above. It does not include a separate build-system file or a project-specific compiler configuration in the supplied directory. Integration therefore requires a toolchain and build configuration that target the ATmega328P and provide the AVR register definitions, AVR delay support, and standard I/O functions used by the source.

Although the implementation files use the `.ino` extension, the supplied implementation uses direct AVR register access and a conventional `main()` entry point rather than Arduino framework calls such as `pinMode()`, `digitalWrite()`, or `analogRead()`. This document describes the source files and implementation as submitted. The file extension is retained from the supplied project structure; the application logic itself is register-level AVR code.

The source also includes `sprintf()` for display and UART formatting. The successful target build must link the standard-library functionality required by this call and provide a suitable buffer/runtime configuration for the ATmega328P.

