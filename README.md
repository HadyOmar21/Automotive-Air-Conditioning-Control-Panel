# Embedded Systems Project Report: Automotive-Air-Conditioning-Control-Panel

## 1. Introduction

The **Automotive-Air-Conditioning-Control-Panel** is an embedded-system project developed for the Embedded System Design & Development coursework (KH5023FTE). The project demonstrates an automotive climate-control panel using an ATmega328P-based controller.

The system measures temperature through an LM35 analogue sensor and allows the user to configure a required temperature using a 4×4 keypad. The controller compares the measured temperature with the saved setpoint and controls a DC fan in one of two directions through an L298N H-bridge. It supports Normal and ECO operating modes, displays the current temperature, setpoint, operating mode, and fan speed on a 16×2 I²C LCD, and stores the setpoint in the microcontroller's internal EEPROM so it is retained after restart. UART is used for status and diagnostic messages. Sensor faults are detected and cause the fan to stop when a fault is confirmed.

The completed prototype was tested on the assembled hardware. All 51 scenarios documented in the project's test-case specification passed.

## 2. Project Code

**GitHub Repository:**  
[submission_repo](https://github.com/HadyOmar21/Automotive-Air-Conditioning-Control-Panel)

**Local Root Directory**  
[link_to_local_root_directory](./code/main/)

## 3. Test Cases

Test cases are documented in **[Robot Framework](https://robotframework.org/)** test-case format. The specification contains 51 scenarios covering normal operation, boundary conditions, invalid inputs, sensor faults and recovery, motor control, and peripheral interfaces. All scenarios passed on the assembled prototype.

[robot_tests](./Test/Test_Cases.robot)

## 4. Bill of Materials (BOM)

**BOM**  
[bom_file](./bom/bom.csv)

**Optimized BOM**  
[optimized_bom_file](./bom/optimized_bom.csv)

## 5. Video Demonstration

[recorded_video](./video/sample_video.mp4)

## 6. Design

[design_document](./design/project_design.md)
