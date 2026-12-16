*** Settings ***
Documentation    Embedded Systems Project Test Cases
...              Manual Robot Framework test-case specification for the submitted Arduino/ATmega328P cabin climate controller.
...              Scope follows the uploaded source: LM35 on ADC0, 4x4 keypad, 16x2 I2C LCD at 0x27, status LED on A2,
...              L298N bridge B using IN3=D2, IN4=D3, ENB/PWM=D9, UART at 9600 baud, and internal ATmega EEPROM.
...              Bench preconditions: Arduino powered from the stated 9 V source; L298N motor supply powered separately
...              from the stated 6 V pack; Arduino GND, L298N GND, and motor-pack negative must be common. LM35 is on A0
...              with the pull-down fitted (the source comment assumes 10 kOhm). Keypad rows are D4/D6/D7/A1 and columns
...              D8/D12/D10/D11. Hardware procedures are logged and then marked SKIP so an unattended Robot run cannot
...              report unperformed physical checks as PASS. Requires Robot Framework 4.0+ for the Skip keyword. Replace
...              Manual Step / Manual Test Pending with real bench-control keywords to automate.
...              The submitted code does not implement an RTC, external I2C EEPROM, Bluetooth, motor-rotation feedback,
...              or supply-voltage monitoring; these are not treated as implemented features in this suite.

*** Test Cases ***
TC001 - First boot with uninitialised EEPROM
    [Documentation]    Verify that a fresh or uninitialised EEPROM loads and stores the default setpoint of 22 C.
    [Tags]    manual    startup    eeprom
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Disconnect Arduino power. Prepare EEPROM address 0 with a value other than 0xA5 (or use a fresh device); make address 1 erased or arbitrary. Keep the sensor connected and the motor in a safe, unloaded test condition.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Reconnect the Arduino 9 V supply and allow the controller to complete startup.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller uses setpoint 22 C, writes 22 to EEPROM address 1 and 0xA5 to address 0, prints the ready message on UART, and shows the startup screen before normal status updates.
    Manual Test Pending

TC002 - Boot with a valid saved setpoint
    [Documentation]    Verify that a previously saved setpoint in the valid range is restored after reset.
    [Tags]    manual    startup    eeprom
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Save a known setpoint such as 37 C using the keypad. Wait for the save confirmation and complete EEPROM write before removing power.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Power-cycle the Arduino and reconnect the UART monitor.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller loads 37 C rather than replacing it with the 22 C default; the LCD and UART status report show SP=37.
    Manual Test Pending

TC003 - Invalid EEPROM magic value
    [Documentation]    Verify fallback to the default setpoint when the EEPROM validity marker is missing or corrupted.
    [Tags]    manual    startup    eeprom    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Using an EEPROM programmer or test harness, set EEPROM address 0 to any value other than 0xA5 and address 1 to a valid value such as 40.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Reset or power-cycle the controller.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The invalid marker causes the stored setpoint to be ignored; the controller restores 22 C and rewrites the marker and default setpoint.
    Manual Test Pending

TC004 - Out-of-range setpoint stored in EEPROM
    [Documentation]    Verify that a corrupted stored setpoint greater than 99 C is rejected at startup.
    [Tags]    manual    startup    eeprom    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set EEPROM address 0 to 0xA5 and address 1 to 100 (also repeat with 255 if the test harness permits).

    # Act (Perform the action to be tested)
    Manual Step    ACT: Power-cycle the controller.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller rejects the invalid stored value, uses 22 C, and repairs EEPROM address 1 to 22.
    Manual Test Pending

TC005 - Save a one-digit setpoint
    [Documentation]    Verify that a single numeric digit followed by # is accepted and saved.
    [Tags]    manual    keypad    setpoint    eeprom
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Power up with a valid sensor. Note the current setpoint from the LCD or UART.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press 7, wait for each key event to debounce, then press #.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The setpoint becomes 7 C, UART prints SETPOINT SAVED: 7 C, the LCD displays SP:07C, and the value is stored in EEPROM.
    Manual Test Pending

TC006 - Save the minimum setpoint of zero
    [Documentation]    Verify that zero is an accepted setpoint and is not treated as empty input.
    [Tags]    manual    keypad    setpoint    boundary    eeprom
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Power up and ensure no digit is pending in the keypad input buffer.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press 0 then # (repeat with 0, 0, # if the keypad test procedure uses two digits).

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller saves setpoint 0 C, reports the saved value, displays SP:00C, and restores 0 C after a power cycle.
    Manual Test Pending

TC007 - Save the maximum setpoint of 99
    [Documentation]    Verify acceptance of the largest setpoint representable by the two-digit keypad input.
    [Tags]    manual    keypad    setpoint    boundary    eeprom
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Power up and ensure the setpoint entry buffer is empty.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press 9, 9, then #, observing the required debounce and release between key presses.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller saves 99 C, prints SETPOINT SAVED: 99 C, displays SP:99C, and retains 99 C after reset.
    Manual Test Pending

TC008 - Ignore a third digit after two-digit entry
    [Documentation]    Verify that keypad input is limited to two digits and extra digits do not overflow or change the pending value.
    [Tags]    manual    keypad    setpoint    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Power up and ensure the entry buffer is empty.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press 1, 2, then 3, followed by #.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The third digit is ignored because two digits are already buffered; the saved setpoint is 12 C, not 123 C or a wrapped value.
    Manual Test Pending

TC009 - Clear partial entry and ignore save with no digits
    [Documentation]    Verify the * clear function and that # with an empty buffer does not write a new setpoint.
    [Tags]    manual    keypad    setpoint    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Record the currently saved setpoint and note its EEPROM value using a test harness if available.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press 4, then *, then #. Also press # once more with no digits entered.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The partial value is discarded, the setpoint remains unchanged, no SETPOINT SAVED message is emitted, and the LCD returns to the normal status line.
    Manual Test Pending

TC010 - Mode key cancels a pending setpoint entry
    [Documentation]    Verify that C or D clears an incomplete numeric entry without saving it.
    [Tags]    manual    keypad    mode    setpoint
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Record the saved setpoint and ensure the keypad buffer is empty.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press 3, then C, then #. Repeat using D in a separate run.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The pending digit is discarded when C or D is pressed; the operation mode changes as requested, but the saved setpoint is unchanged.
    Manual Test Pending

TC011 - Select ECO mode
    [Documentation]    Verify the C key selects ECO operation and the selected mode is reported.
    [Tags]    manual    keypad    mode    eco
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Start in NORMAL mode with a valid sensor and a temperature that requires fan operation.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press C and allow the next LCD and UART updates.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: UART prints MODE=ECO, the LCD mode indicator changes to E, and the commanded fan speed is 75 percent of the corresponding normal-mode speed, rounded as implemented.
    Manual Test Pending

TC012 - Select NORMAL mode
    [Documentation]    Verify the D key selects NORMAL operation and removes ECO speed scaling.
    [Tags]    manual    keypad    mode    normal
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Start in ECO mode with a valid sensor and a temperature that requires fan operation.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press D and allow the next control and display updates.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: UART prints MODE=NORMAL, the LCD mode indicator changes to N, and the command returns to the unscaled NORMAL speed for the same temperature error.
    Manual Test Pending

TC013 - Unassigned keypad keys A and B
    [Documentation]    Verify that keys A and B have no assigned application action.
    [Tags]    manual    keypad    negative
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Record the current setpoint, operation mode, and fan command.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press A and then B individually, allowing each key to debounce.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Neither key changes the setpoint, mode, fan command, or EEPROM contents; no save or mode-change message is generated.
    Manual Test Pending

TC014 - Verify the complete keypad key map
    [Documentation]    Verify the 4 by 4 matrix maps each physical key to the expected character.
    [Tags]    manual    keypad    mapping
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Connect the keypad according to the source mapping: row outputs D4, D6, D7, A1; column inputs D8, D12, D10, D11. Keep all other keys released.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press each physical key individually and compare the detected key event with the expected matrix: 1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Every physical key is detected as the character at its expected row and column; numeric, clear, save, ECO, and NORMAL keys perform only their assigned actions.
    Manual Test Pending

TC015 - Keypad debounce, held key, and re-press
    [Documentation]    Verify the two-sample debounce and the requirement for a stable release before a key can generate another event.
    [Tags]    manual    keypad    debounce    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Start with all keys released and monitor the detected key events or resulting UART/LCD actions.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply brief contact bounce that does not remain stable for two consecutive scans; then hold one key continuously; release it for at least two stable scans and press it again.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Brief unstable transitions do not create a key event. A held key generates one event only, not repeated events. A new event is generated only after a stable release followed by a new stable press.
    Manual Test Pending

TC016 - Typical LM35 temperature conversion and reporting
    [Documentation]    Verify the ADC-based LM35 conversion and normal display/reporting at a representative room temperature.
    [Tags]    manual    temperature    adc    lcd    uart
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Connect the LM35 output to A0, sensor supply and ground correctly, and keep the pull-down arrangement fitted. Use a reference thermometer near 25 C.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Allow at least two temperature update intervals for the 32-sample average and display to settle.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The displayed and serial temperatures are close to the reference within sensor and ADC quantisation tolerance; UART reports T, SP, ADC, FAN, MODE, SPEED, and SENSOR fields.
    Manual Test Pending

TC017 - LM35 averaging with normal signal variation
    [Documentation]    Verify that the 32-sample averaging and ADC-spread measurement tolerate small normal fluctuations.
    [Tags]    manual    temperature    filtering
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use a stable LM35 signal or a controlled ADC test source whose sample spread remains at or below 25 ADC counts and whose average is within the valid temperature range.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Allow a complete 32-sample temperature read and observe the reported temperature and sensor status.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The reported temperature follows the rounded average, the measured spread is no greater than 25, and the sensor is not declared faulty.
    Manual Test Pending

TC018 - Exact climate deadband boundaries
    [Documentation]    Verify that the fan is stopped at the setpoint and at both inclusive 0.5 C deadband boundaries.
    [Tags]    manual    climate    deadband    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C and select NORMAL mode. Start with the fan stopped.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply 21.5 C, 22.0 C, and 22.5 C in sequence, allowing each temperature update to complete.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The climate mode remains STOP at all three values. The fan enable output is disabled and the stop direction state is applied.
    Manual Test Pending

TC019 - Heating demand and motor direction
    [Documentation]    Verify heating mode is selected when cabin temperature is more than 0.5 C below the setpoint.
    [Tags]    manual    climate    heating    motor    direction
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C, select NORMAL mode, and verify the motor supply and common ground are present.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply a valid temperature such as 21.4 C and wait for the next temperature update.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The status is HEAT; L298N IN3/D2 is HIGH, IN4/D3 is LOW, and ENB/D9 receives the commanded PWM signal.
    Manual Test Pending

TC020 - Cooling demand and motor direction
    [Documentation]    Verify cooling mode is selected when cabin temperature is more than 0.5 C above the setpoint.
    [Tags]    manual    climate    cooling    motor    direction
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C, select NORMAL mode, and verify the motor supply and common ground are present.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply a valid temperature such as 22.6 C and wait for the next temperature update.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The status is COOL; L298N IN3/D2 is LOW, IN4/D3 is HIGH, and ENB/D9 receives the commanded PWM signal.
    Manual Test Pending

TC021 - Low fan-speed selection
    [Documentation]    Verify the 60 percent normal speed command for an active temperature error below 2.0 C.
    [Tags]    manual    climate    speed    low    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C and select NORMAL mode. Use a valid, stable sensor signal.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply 20.1 C for heating and then 23.9 C for cooling, allowing a control update each time.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Both active conditions select LOW speed at 60 percent in NORMAL mode; the PWM command corresponds to 153 out of 255.
    Manual Test Pending

TC022 - Medium fan-speed threshold and exact 6.0 C boundary
    [Documentation]    Verify MEDIUM speed above a 3.0 C error and at an exact 6.0 C error.
    [Tags]    manual    climate    speed    medium    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C and select NORMAL mode. Ensure the fan is operating in a known direction.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply temperatures representing an absolute setpoint error of 3.1 C and then exactly 6.0 C; repeat on the opposite side of the setpoint if practical.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The 3.1 C and 6.0 C errors select MEDIUM speed at 80 percent. The exact 6.0 C boundary does not select HIGH because the code uses a strict greater-than comparison.
    Manual Test Pending

TC023 - High fan-speed threshold
    [Documentation]    Verify HIGH speed is selected only when the absolute setpoint error is greater than 6.0 C.
    [Tags]    manual    climate    speed    high    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C and select NORMAL mode with a valid sensor.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Apply a temperature corresponding to a 6.1 C error, such as 15.9 C or 28.1 C.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The fan selects HIGH speed at 100 percent and the PWM output is a steady HIGH level for the 255 command.
    Manual Test Pending

TC024 - Speed hysteresis between 2.0 C and 3.0 C
    [Documentation]    Verify the previous normal-speed level is retained in the 2.0 to 3.0 C hysteresis band.
    [Tags]    manual    climate    speed    hysteresis
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set the setpoint to 22 C. Perform one run after establishing a previous LOW speed of 60 percent, and a second run after establishing a previous MEDIUM speed of 80 percent.

    # Act (Perform the action to be tested)
    Manual Step    ACT: In each run, move the temperature error into the 2.0 to 3.0 C band, for example 2.5 C, without changing the direction.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: After a previous LOW level, the command remains 60 percent. After a previous MEDIUM or HIGH level, the command remains 80 percent. The result follows previous.normal_speed, not the ECO-scaled output.
    Manual Test Pending

TC025 - ECO speed scaling at all three normal levels
    [Documentation]    Verify ECO applies the configured 75 percent scaling and rounding to LOW, MEDIUM, and HIGH commands.
    [Tags]    manual    climate    eco    speed    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Set a valid sensor and setpoint. Record PWM or serial SPEED in NORMAL mode at each base speed level.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Select ECO mode with C at LOW, MEDIUM, and HIGH temperature errors in separate runs.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The reported ECO commands are 45, 60, and 75 percent respectively (rounded using the firmware formula); the underlying NORMAL levels remain 60, 80, and 100 percent.
    Manual Test Pending

TC026 - Switch ECO and NORMAL while the fan is already running
    [Documentation]    Verify same-direction mode changes update PWM without an unnecessary motor restart or reversal delay.
    [Tags]    manual    motor    eco    transition    pwm
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Run the fan in a fixed direction at a known NORMAL speed and monitor D9 with an oscilloscope or logic analyser.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Press C to select ECO, then D to return to NORMAL while keeping the temperature and fan direction unchanged.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: PWM duty changes to the scaled/unscaled value. The direction pins remain unchanged, no 1 second direction dead-time occurs, and the 250 ms startup boost is not repeated for same-direction speed updates.
    Manual Test Pending

TC027 - Motor startup boost and final PWM duty
    [Documentation]    Verify a fresh motor start applies the short full-duty boost before the requested speed.
    [Tags]    manual    motor    pwm    startup
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Stop the fan. Connect an oscilloscope or logic analyser to ENB/D9 and confirm the L298N motor supply and common ground.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Create a new heating or cooling demand at 60 or 80 percent speed.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: ENB is first disabled while direction is selected, then receives a 100 percent startup pulse for approximately 250 ms, then changes to the requested duty: 153 for 60 percent or 204 for 80 percent.
    Manual Test Pending

TC028 - Same-direction speed adjustment
    [Documentation]    Verify an ordinary speed change in the same direction updates the PWM directly.
    [Tags]    manual    motor    pwm    transition
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Run the motor continuously in HEAT or COOL and monitor ENB/D9 and IN3/IN4.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Change temperature error enough to move between LOW, MEDIUM, and HIGH while keeping the same fan direction.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The PWM duty changes to the new requested value; direction pins do not swap, there is no 1 second dead-time, and no additional 250 ms startup boost is applied.
    Manual Test Pending

TC029 - Safe heating-to-cooling or cooling-to-heating reversal
    [Documentation]    Verify direction reversal disables the bridge, waits for the configured dead-time, then restarts in the opposite direction.
    [Tags]    manual    motor    direction    reversal    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Run the fan in one direction with a valid sensor and monitor D2, D3, and D9.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Change the setpoint or temperature so the climate mode crosses from HEAT to COOL, or from COOL to HEAT.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: ENB is set to zero first, both direction outputs enter the STOP state during the approximately 1000 ms dead-time, then the opposite direction is selected and the 250 ms startup boost is applied before the requested speed.
    Manual Test Pending

TC030 - Fan stop output state
    [Documentation]    Verify the driver stops the motor correctly when the climate output returns to STOP.
    [Tags]    manual    motor    stop    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Run the fan, then prepare a valid temperature at or inside the setpoint deadband.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Allow the next temperature/control update to complete.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: ENB/D9 is disabled with zero duty, IN3/D2 and IN4/D3 are both HIGH as defined by the driver STOP state, the fan stops, and the status LED is LOW when no sensor fault is pending.
    Manual Test Pending

TC031 - Lower ADC sensor-fault threshold and pull-down behaviour
    [Documentation]    Verify the A0 pull-down causes a disconnected sensor to be recognised as a low ADC fault, and check the 10/11-count boundary.
    [Tags]    manual    sensor    fault    adc    low    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Confirm the pull-down resistor is fitted from A0 to GND (the source comment describes 10 kOhm). Start with the LM35 connected and a valid reading.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Unplug the LM35 signal and observe A0/ADC. In a controlled test harness, separately exercise averaged and instantaneous ADC values of 10 and 11 counts.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: A value at or below 10 counts is treated as a low-side fault. A value of 11 is above the ADC low threshold, but is valid only if the calculated temperature is also at least 5.0 C and the sample spread is acceptable.
    Manual Test Pending

TC032 - High ADC threshold and A0 over-range fault
    [Documentation]    Verify an input near the ADC full-scale range is treated as a sensor fault.
    [Tags]    manual    sensor    fault    adc    high    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use a current-limited 0 to 5 V test source or an ADC-register test harness; never apply a voltage above the Arduino input limit. Keep grounds common.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Raise the A0 test input so the raw or averaged ADC reaches 1021 counts or higher.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The high-side ADC condition starts the sensor-fault timer. If it persists for the confirmation period, the controller reports SENSOR=FAULT, displays the sensor error, and stops the fan.
    Manual Test Pending

TC033 - Temperature validity limits
    [Documentation]    Verify the configured 5.0 C to 150.0 C temperature checks, including inclusive endpoints and ADC constraints.
    [Tags]    manual    sensor    fault    temperature    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use a controlled ADC/LM35 simulator or unit-test harness to set temperature_x10 at 49, 50, 1500, and 1501 while recording the averaged ADC and sample spread.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Run each boundary value through the same validity check used by the main loop.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Values below 50 or above 1500 are invalid. The temperature comparison accepts 50 and 1500 inclusively, but the independent ADC checks must also pass; in particular, the averaged ADC must be greater than 10, so a nominal 5.0 C input that quantises to 10 counts is still rejected by the ADC condition.
    Manual Test Pending

TC034 - ADC sample-spread threshold
    [Documentation]    Verify the firmware accepts a spread of exactly 25 counts and flags a spread greater than 25.
    [Tags]    manual    sensor    fault    noise    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use an ADC stimulus or register-mock test harness with an average temperature inside the valid range.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Run one 32-sample block with maximum-minus-minimum equal to 25, then another with spread equal to 26.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Spread 25 is accepted. Spread 26 makes the sensor reading invalid and starts the fault-confirmation process; a confirmed fault eventually stops the fan.
    Manual Test Pending

TC035 - Brief sensor disconnection shorter than the fault-confirmation period
    [Documentation]    Verify a transient low-ADC fault does not immediately stop an otherwise running fan.
    [Tags]    manual    sensor    fault    transient
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Run the fan in a stable HEAT or COOL condition. Confirm the pull-down is fitted and monitor motor output and UART status.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Disconnect the LM35 signal for clearly less than 3 seconds, then reconnect it before the confirmation period elapses.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller may report SENSOR=PENDING during the interruption, but it does not latch SENSOR=FAULT or stop the fan solely for this short interruption. After valid samples return, the fault timer clears.
    Manual Test Pending

TC036 - Persistent sensor disconnection stops the fan
    [Documentation]    Verify a sensor fault that persists through the configured confirmation interval causes a safe stop.
    [Tags]    manual    sensor    fault    persistent
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Run the fan in a stable HEAT or COOL condition. Confirm the A0 pull-down and common ground, and monitor D2, D3, D9, LCD, and UART.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Disconnect the LM35 signal and leave it disconnected for longer than the nominal 3000 ms confirmation period.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The sensor is initially PENDING while the previous climate command is retained. Once the confirmation threshold is reached, the fan stops, ENB is disabled, the LCD shows SENSOR ERROR / CHECK SENSOR, and UART reports SENSOR=FAULT.
    Manual Test Pending

TC037 - Recover after a confirmed sensor fault
    [Documentation]    Verify a valid sensor signal clears the fault and permits normal climate control to resume.
    [Tags]    manual    sensor    fault    recovery
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Cause a persistent sensor fault until SENSOR=FAULT is confirmed and the fan is stopped.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Reconnect the LM35 correctly and wait for at least one complete 32-sample temperature update plus the next control/display update.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The fault timer and confirmation flag clear after valid raw and averaged readings return. The LCD returns to normal parameters, UART reports SENSOR=OK, and the fan restarts only if the measured temperature requires heating or cooling.
    Manual Test Pending

TC038 - Invalid sensor at power-up
    [Documentation]    Verify the controller remains safe when the LM35 is disconnected during startup.
    [Tags]    manual    sensor    fault    startup
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Disconnect the LM35 signal while leaving the A0 pull-down connected. Ensure EEPROM contains a valid setpoint.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Power up the Arduino and wait through the sensor-fault confirmation interval; then reconnect the sensor.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The fan does not start from an invalid reading. A persistent fault is reported and displayed; after reconnection and valid sampling, normal control resumes if required.
    Manual Test Pending

TC039 - Pending fault indication and last valid temperature
    [Documentation]    Verify the last valid temperature is retained on the LCD while a sensor fault is pending, and understand the status LED behaviour.
    [Tags]    manual    sensor    fault    pending    lcd    led
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Operate with a valid temperature and record the last valid value shown on the LCD. Keep the fan running.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Disconnect the sensor for less than the confirmation period and observe the LCD, LED, and motor.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: During the pending period the fan retains its previous command and the LCD continues to use the last valid temperature. The status LED is HIGH during a pending fault; it is also HIGH during normal fan operation, so it is not a fault-only indicator. The explicit SENSOR ERROR screen appears only after confirmation.
    Manual Test Pending

TC040 - LCD content, 16-character line clearing, and status updates
    [Documentation]    Verify the 16 by 2 LCD shows the current temperature, setpoint, operating mode, fan state, and speed without stale characters.
    [Tags]    manual    lcd    display    formatting
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Connect a 16 by 2 I2C LCD at address 0x27. Confirm SDA/SCL wiring and start with a valid sensor.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Observe normal STOP, HEAT, and COOL states; enter a one- and two-digit setpoint; then clear the entry and change between ECO and NORMAL.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Row 1 shows temperature and setpoint. Row 2 shows SET prompt during entry or HEAT/COOL/STOP, mode letter, and speed otherwise. Each row is rewritten to 16 characters, so shorter messages leave spaces rather than stale characters.
    Manual Test Pending

TC041 - LCD unavailable or I2C device not acknowledged
    [Documentation]    Verify LCD initialisation failure is reported without preventing the remaining controller from operating.
    [Tags]    manual    lcd    i2c    negative
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Disconnect the LCD backpack or use an incorrect I2C address while keeping the keypad, LM35, motor driver, and UART connected.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Power-cycle the controller, then change a setpoint or operating mode and create a safe motor demand.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: UART prints ERROR: LCD NOT FOUND followed by the controller-ready messages. The main control loop, keypad, sensor reading, serial reporting, and motor control continue without relying on the LCD.
    Manual Test Pending

TC042 - UART startup messages and periodic status report
    [Documentation]    Verify serial communication uses 9600 baud and reports state changes and sensor data at the configured interval.
    [Tags]    manual    uart    reporting
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Connect the Arduino to a serial monitor configured for 9600 baud, 8 data bits, no parity, and 1 stop bit.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Reset the controller, save a setpoint, select ECO and NORMAL, and allow several temperature-update intervals.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The ready and keypad-help messages appear. Mode and setpoint actions produce their respective messages. Approximately once per temperature update, the status line includes T, SP, ADC, FAN, MODE, SPEED, and SENSOR with readable values.
    Manual Test Pending

TC043 - Setpoint persistence after full power cycle
    [Documentation]    Verify a keypad-saved setpoint survives removal and restoration of Arduino power.
    [Tags]    manual    eeprom    persistence    power
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Save a distinctive valid setpoint such as 63 C. Wait until the save confirmation is printed and the EEPROM write has completed.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Remove the Arduino 9 V supply completely, wait briefly, restore it, and observe startup.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The controller reloads 63 C from its internal ATmega328P EEPROM. The default 22 C is not loaded while the validity marker and setpoint remain valid.
    Manual Test Pending

TC044 - Separate Arduino and motor supplies
    [Documentation]    Verify the Arduino 9 V supply and separate 6 V motor supply operate independently while sharing a signal reference.
    [Tags]    manual    power    hardware    integration
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Power the Arduino from the stated 9 V source and the L298N motor supply from the 4-cell 6 V pack. Verify Arduino GND, L298N GND, and motor-supply negative are common. Verify the motor is driven through L298N bridge B, not an Arduino I/O pin.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Run a normal fan demand. Then remove only the 6 V motor supply while leaving Arduino power connected; restore the motor supply.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The Arduino remains powered and continues keypad, LCD, UART, and control operation without resetting. With motor power absent the fan cannot physically rotate even though the controller may continue issuing PWM/direction commands; after motor power is restored the fan follows the current command. The firmware has no motor-supply or motor-rotation feedback.
    Manual Test Pending

TC045 - ADC channel range guard
    [Documentation]    Verify ADC_ReadChannel accepts channels 0 through 5 and rejects a channel above 5.
    [Tags]    manual    unit    adc    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Build a small AVR register-mock or simulator test for adc.ino; preserve the production firmware and record the ADC register state before each call.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Call ADC_ReadChannel for a supported channel and then call it with channel 6 (also test 255).

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Supported channels initiate a conversion and return the ADC result. A channel greater than 5 returns 0 immediately without starting a conversion.
    Manual Test Pending

TC046 - EEPROM address boundary and unchanged-byte update
    [Documentation]    Verify EEPROM access is bounded to the 1024-byte ATmega328P EEPROM range and unchanged data is not rewritten.
    [Tags]    manual    unit    eeprom    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use an AVR simulator or register-mock harness with EEPROM state observable. Back up any test data before writing.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Read and write address 1023; then read and attempt to write address 1024. Finally call EEPROM_UpdateByte with the value already stored at a valid address.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Address 1023 is accepted. Address 1024 reads as 0xFF and writes are ignored. Writing a byte that already matches the stored value returns without starting a new EEPROM write cycle.
    Manual Test Pending

TC047 - DC motor driver invalid arguments and speed clamp
    [Documentation]    Verify unsupported motor IDs and directions are ignored and requested speeds above 100 percent are clamped.
    [Tags]    manual    unit    motor    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use an AVR register-mock or simulator harness and record motor direction pins and PWM registers after DC_Init.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Call DC_Start with MotorID 1, with an invalid direction value, with speed 0, and with valid MotorID 0 at speeds 100, 101, and 255. Also call DC_GetPwmDuty at these boundaries.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Invalid motor IDs and directions leave the driver outputs unchanged. Speed 0 stops the motor. DC_GetPwmDuty maps 100, 101, and 255 to 255 (100 percent); normal test points 60 and 80 map to 153 and 204.
    Manual Test Pending

TC048 - PWM duty endpoints and unsupported channels
    [Documentation]    Verify PWM channel 2 handles zero, intermediate, and full duty correctly and ignores unsupported channel IDs.
    [Tags]    manual    unit    pwm    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use an AVR register-mock or logic analyser on the Timer1 OC1A output corresponding to Arduino D9.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Call Pwm_SetDutyCycle on channel 2 with 0, 1, 254, and 255. Then call it with unused channels 0, 1, 3, 4, and 5.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Duty 0 disconnects OC1A and holds ENB LOW; duty 255 produces a steady HIGH output; intermediate values configure Timer1 PWM. Unsupported channels do not alter the configured motor PWM output.
    Manual Test Pending

TC049 - LCD cursor and line-length boundaries
    [Documentation]    Verify invalid LCD cursor coordinates are ignored and line writes stay within the 16 by 2 display.
    [Tags]    manual    unit    lcd    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Connect the LCD and use a test harness or temporary diagnostic call sequence for LCD_I2C_SetCursor and LCD_I2C_WriteLine.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Test valid row/column edges (1,1) and (2,16), invalid rows 0 and 3, and invalid columns 0 and 17. Write a string longer than 16 characters and one shorter than 16.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: Only valid cursor coordinates generate cursor commands. Text longer than 16 characters is limited to the visible line, while shorter line writes fill remaining positions with spaces.
    Manual Test Pending

TC050 - I2C NACK and LCD initialisation failure paths
    [Documentation]    Verify I2C start, address, or data acknowledgement failures are propagated to the LCD initialisation result.
    [Tags]    manual    unit    i2c    error
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use an I2C test harness or controlled bus fixture that can produce START failure, address NACK, and data NACK conditions without shorting the bus.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Exercise each failure during LCD_I2C_Init and observe transaction termination and return status.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: The relevant I2C operation returns an error, the LCD write path reports failure, LCD_I2C_Init returns 0, and the application follows the LCD-not-found UART path rather than treating the display as initialised.
    Manual Test Pending

TC051 - UART zero baud, string length, and unsigned-number boundaries
    [Documentation]    Verify UART helper functions handle zero baud, bounded strings, terminators, and numeric extremes.
    [Tags]    manual    unit    uart    boundary
    # Arrange (Set up the test environment)
    Manual Step    ARRANGE: Use an AVR simulator, UART loopback, or register-mock harness. Capture transmitted bytes and UBRR registers.

    # Act (Perform the action to be tested)
    Manual Step    ACT: Call Uart_SetBaudRate(0), send a string with a size shorter than its length, send a NUL-terminated string with a larger size, and send unsigned values 0 and 65535.

    # Assert (Verify the expected outcome)
    Manual Step    EXPECTED: A zero baud request leaves the baud registers unchanged. String transmission never exceeds Size and stops at NUL. Uart_SendUnsigned transmits 0 correctly and renders 65535 in decimal without missing or reordered digits.
    Manual Test Pending

*** Keywords ***
Manual Step
    [Arguments]    ${instruction}
    Log To Console    ${instruction}

Manual Test Pending
    Skip    Manual hardware or simulator verification is required; this file documents the procedure but does not control the bench.
