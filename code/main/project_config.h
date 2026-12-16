#ifndef PROJECT_CONFIG_H
#define PROJECT_CONFIG_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* ATmega328P / Arduino Uno hardware clock. */
#define UART_BAUD_RATE                  9600UL
#define UART_REPORT_INTERVAL_MS         1000UL

#define ADC_REFERENCE_MV                5000UL
#define LM35_ADC_CHANNEL                0U
#define LM35_AVERAGE_SAMPLES            32U

#define I2C_CLOCK_HZ                    100000UL
#define LCD_I2C_ADDRESS                 0x27U
#define LCD_COLUMNS                     16U
#define LCD_ROWS                        2U

#define SETPOINT_DEFAULT_C              22U
#define SETPOINT_MIN_C                  0U
#define SETPOINT_MAX_C                  99U
#define EEPROM_MAGIC_ADDRESS            0U
#define EEPROM_SETPOINT_ADDRESS         1U
#define EEPROM_MAGIC_VALUE              0xA5U

#define TEMP_UPDATE_INTERVAL_MS         1000UL
#define LCD_UPDATE_INTERVAL_MS          250UL
#define KEYPAD_DEBOUNCE_MS              40UL
#define KEYPAD_SAMPLE_INTERVAL_MS       20UL
#define KEYPAD_DEBOUNCE_SAMPLES          ((KEYPAD_DEBOUNCE_MS + KEYPAD_SAMPLE_INTERVAL_MS - 1UL) / KEYPAD_SAMPLE_INTERVAL_MS)
#define MOTOR_DIRECTION_DEADTIME_MS     1000UL
#define MOTOR_STARTUP_BOOST_MS          250UL

/* Temperature/sensor protection limits.
 * A 10k pull-down from A0 to GND makes an unplugged LM35 output read near 0.
 * With the 5V ADC reference, 10 counts are approximately 49mV / 4.9C.
 */
#define SENSOR_FAULT_ADC_LOW            10U
#define SENSOR_FAULT_ADC_HIGH           1021U
#define SENSOR_FAULT_MAX_ADC_SPREAD     25U
#define SENSOR_FAULT_MIN_TEMP_X10       50U
#define SENSOR_FAULT_MAX_TEMP_X10       1500U
#define SENSOR_FAULT_CONFIRM_MS        3000U

#define CLIMATE_DEADBAND_X10            5U
/* Normal-mode levels use hysteresis between 2.0 C and 3.0 C. */
#define CLIMATE_DELTA_LOW_THRESHOLD_X10 20U  /* Return to LOW below 2.0 C. */
#define CLIMATE_DELTA_MEDIUM_THRESHOLD_X10 30U /* Enter MEDIUM above 3.0 C. */
#define CLIMATE_DELTA_HIGH_THRESHOLD_X10 60U /* Enter HIGH above 6.0 C. */

#define CLIMATE_SPEED_LOW_PERCENT       60U
#define CLIMATE_SPEED_MEDIUM_PERCENT    80U
#define CLIMATE_SPEED_HIGH_PERCENT      100U

/* ECO scales the selected normal-mode command to 75 percent. */
#define ECO_POWER_PERCENT               75U

/* L298N bridge B: ENB uses Timer1 OC1A (D9 / PB1). */
#define MOTOR_B_PWM_CHANNEL             2U

#include <util/delay.h>

#endif
