#include "project_config.h"
#include <stdio.h>
#include "hal_gpio.h"
#include "adc.h"
#include "i2c.h"
#include "lm35.h"
#include "keypad.h"
#include "lcd_i2c.h"
#include "eeprom.h"
#include "dc_motor.h"
#include "uart.h"

/* Hardware connections:
 * LM35: A0, LCD: I2C
 * Keypad: D4/D6/D7/A1 and D8/D12/D10/D11
 * LED: A2, L298N: IN3=D2, IN4=D3, ENB=D9
 */
static const keypad_t system_keypad = {
    {
        { PORTD_INDEX, GPIO_PIN4, GPIO_DIRECTION_OUTPUT, GPIO_HIGH },
        { PORTD_INDEX, GPIO_PIN6, GPIO_DIRECTION_OUTPUT, GPIO_HIGH },
        { PORTD_INDEX, GPIO_PIN7, GPIO_DIRECTION_OUTPUT, GPIO_HIGH },
        { PORTC_INDEX, GPIO_PIN1, GPIO_DIRECTION_OUTPUT, GPIO_HIGH }
    },
    {
        { PORTB_INDEX, GPIO_PIN0, GPIO_DIRECTION_INPUT, GPIO_HIGH },
        { PORTB_INDEX, GPIO_PIN4, GPIO_DIRECTION_INPUT, GPIO_HIGH },
        { PORTB_INDEX, GPIO_PIN2, GPIO_DIRECTION_INPUT, GPIO_HIGH },
        { PORTB_INDEX, GPIO_PIN3, GPIO_DIRECTION_INPUT, GPIO_HIGH }
    }
};

static const pin_config_t status_led = {
    PORTC_INDEX, GPIO_PIN2, GPIO_DIRECTION_OUTPUT, GPIO_LOW
};

typedef enum {
    FAN_STOP = 0U,
    FAN_HEATING,
    FAN_COOLING
} fan_mode_t;

typedef enum {
    OPERATION_NORMAL = 0U,
    OPERATION_ECO
} operation_mode_t;

typedef struct {
    fan_mode_t mode;
    unsigned char normal_speed;
    unsigned char speed;
} climate_output_t;

int main(void)
{
    unsigned char setpoint;
    unsigned char digit_count = 0U;
    unsigned char input_value = 0U;
    unsigned char lcd_ok;
    unsigned char temp_updated;
    unsigned char sensor_fault;
    unsigned char fault_confirmed = 0U;
    unsigned char text_size;

    unsigned int temp_x10;
    unsigned int last_temp_x10 = 0U;
    unsigned int raw_adc;
    unsigned int fault_time = 0U;
    unsigned int temp_time = 0U;
    unsigned int lcd_time = 0U;

    char key;
    char text[96];

    operation_mode_t op_mode = OPERATION_NORMAL;
    climate_output_t climate = { FAN_STOP, 0U, 0U };
    climate_output_t previous = { FAN_STOP, 0U, 0U };

    /* 1. Start the hardware. */
    Uart_Init();
    ADC_Init();
    LM35_Init();
    I2C_Init();
    Keypad_Init(&system_keypad);
    gpio_pin_initialize(&status_led);
    DC_Init();

    /* Load the saved temperature. */
    setpoint = EEPROM_ReadByte(EEPROM_SETPOINT_ADDRESS);
    if ((EEPROM_ReadByte(EEPROM_MAGIC_ADDRESS) != EEPROM_MAGIC_VALUE) ||
        (setpoint > SETPOINT_MAX_C)) {
        setpoint = SETPOINT_DEFAULT_C;
        EEPROM_UpdateByte(EEPROM_SETPOINT_ADDRESS, setpoint);
        EEPROM_UpdateByte(EEPROM_MAGIC_ADDRESS, EEPROM_MAGIC_VALUE);
    }

    lcd_ok = LCD_I2C_Init();
    if (lcd_ok != 0U) {
        LCD_I2C_WriteLine(1U, "CABIN CLIMATE");
        LCD_I2C_WriteLine(2U, "Starting system");
    } else {
        Uart_SendString("ERROR: LCD NOT FOUND\r\n",
                        sizeof("ERROR: LCD NOT FOUND\r\n") - 1U);
    }

    Uart_SendString("CABIN CLIMATE CONTROLLER READY\r\n",
                    sizeof("CABIN CLIMATE CONTROLLER READY\r\n") - 1U);
    Uart_SendString("KEYPAD: #=SAVE, *=CLEAR, C=ECO, D=NORMAL\r\n",
                    sizeof("KEYPAD: #=SAVE, *=CLEAR, C=ECO, D=NORMAL\r\n") - 1U);

    /* Read the first temperature. */
    temp_x10 = LM35_ReadTemperatureX10();
    if ((LM35_GetLastADC() > SENSOR_FAULT_ADC_LOW) &&
        (LM35_GetLastADC() < SENSOR_FAULT_ADC_HIGH) &&
        (LM35_GetLastADCSpread() <= SENSOR_FAULT_MAX_ADC_SPREAD) &&
        (temp_x10 >= SENSOR_FAULT_MIN_TEMP_X10) &&
        (temp_x10 <= SENSOR_FAULT_MAX_TEMP_X10)) {
        last_temp_x10 = temp_x10;
    }

    while (1) {
        /* 2. Read the keypad. C = Eco, D = Normal, # = Save, * = Clear. */
        key = Keypad_GetKeyEvent(&system_keypad);

        if ((key == 'C') || (key == 'D')) {
            digit_count = 0U;
            input_value = 0U;

            if (key == 'C') {
                op_mode = OPERATION_ECO;
                Uart_SendString("MODE=ECO\r\n", sizeof("MODE=ECO\r\n") - 1U);
            } else {
                op_mode = OPERATION_NORMAL;
                Uart_SendString("MODE=NORMAL\r\n", sizeof("MODE=NORMAL\r\n") - 1U);
            }
        } else if ((key >= '0') && (key <= '9') && (digit_count < 2U)) {
            input_value = (unsigned char)(input_value * 10U + (unsigned char)(key - '0'));
            digit_count++;
        } else if (key == '*') {
            digit_count = 0U;
            input_value = 0U;
        } else if ((key == '#') && (digit_count > 0U)) {
            if (input_value <= SETPOINT_MAX_C) {
                setpoint = input_value;
                EEPROM_UpdateByte(EEPROM_SETPOINT_ADDRESS, setpoint);
                EEPROM_UpdateByte(EEPROM_MAGIC_ADDRESS, EEPROM_MAGIC_VALUE);
                Uart_SendString("SETPOINT SAVED: ", sizeof("SETPOINT SAVED: ") - 1U);
                Uart_SendUnsigned(setpoint);
                Uart_SendString(" C\r\n", sizeof(" C\r\n") - 1U);
            } else {
                Uart_SendString("SETPOINT REJECTED\r\n",
                                sizeof("SETPOINT REJECTED\r\n") - 1U);
            }

            digit_count = 0U;
            input_value = 0U;
        }

        _delay_ms(KEYPAD_SAMPLE_INTERVAL_MS);
        temp_time += KEYPAD_SAMPLE_INTERVAL_MS;
        lcd_time += KEYPAD_SAMPLE_INTERVAL_MS;

        /* 3. Read the temperature every second. */
        temp_updated = 0U;
        if (temp_time >= TEMP_UPDATE_INTERVAL_MS) {
            temp_time = 0U;
            temp_x10 = LM35_ReadTemperatureX10();
            temp_updated = 1U;

            if ((LM35_GetLastADC() > SENSOR_FAULT_ADC_LOW) &&
                (LM35_GetLastADC() < SENSOR_FAULT_ADC_HIGH) &&
                (LM35_GetLastADCSpread() <= SENSOR_FAULT_MAX_ADC_SPREAD) &&
                (temp_x10 >= SENSOR_FAULT_MIN_TEMP_X10) &&
                (temp_x10 <= SENSOR_FAULT_MAX_TEMP_X10)) {
                last_temp_x10 = temp_x10;
            }
        }

        /* 4. Check the sensor. Stop the fan if the fault lasts 3 seconds. */
        raw_adc = ADC_ReadChannel(LM35_ADC_CHANNEL);
        sensor_fault = 0U;

        if ((LM35_GetLastADC() <= SENSOR_FAULT_ADC_LOW) ||
            (LM35_GetLastADC() >= SENSOR_FAULT_ADC_HIGH) ||
            (LM35_GetLastADCSpread() > SENSOR_FAULT_MAX_ADC_SPREAD) ||
            (temp_x10 < SENSOR_FAULT_MIN_TEMP_X10) ||
            (temp_x10 > SENSOR_FAULT_MAX_TEMP_X10)) {
            sensor_fault = 1U;
        }

        if ((raw_adc <= SENSOR_FAULT_ADC_LOW) ||
            (raw_adc >= SENSOR_FAULT_ADC_HIGH) || (sensor_fault != 0U)) {
            if (fault_time < SENSOR_FAULT_CONFIRM_MS) {
                fault_time += KEYPAD_SAMPLE_INTERVAL_MS;
                if (fault_time > SENSOR_FAULT_CONFIRM_MS) {
                    fault_time = SENSOR_FAULT_CONFIRM_MS;
                }
            }

            if ((fault_time >= SENSOR_FAULT_CONFIRM_MS) &&
                (((raw_adc <= SENSOR_FAULT_ADC_LOW) ||
                  (raw_adc >= SENSOR_FAULT_ADC_HIGH)) ||
                 ((temp_updated != 0U) && (sensor_fault != 0U)))) {
                fault_confirmed = 1U;
            }
        } else {
            fault_time = 0U;
            fault_confirmed = 0U;
        }

        /* 5. Choose fan direction and speed. */
        if (fault_time > 0U) {
            climate = previous;
            if (fault_confirmed != 0U) {
                climate.mode = FAN_STOP;
                climate.normal_speed = 0U;
                climate.speed = 0U;
            }
            gpio_pin_write_logic(&status_led, GPIO_HIGH);
        } else {
            unsigned int target_x10 = (unsigned int)setpoint * 10U;
            unsigned int delta_x10 = 0U;

            climate.mode = FAN_STOP;
            climate.normal_speed = 0U;
            climate.speed = 0U;

            if ((temp_x10 + CLIMATE_DEADBAND_X10) < target_x10) {
                delta_x10 = target_x10 - temp_x10;
                climate.mode = FAN_HEATING;
            } else if (temp_x10 > (target_x10 + CLIMATE_DEADBAND_X10)) {
                delta_x10 = temp_x10 - target_x10;
                climate.mode = FAN_COOLING;
            }

            if (climate.mode != FAN_STOP) {
                if (delta_x10 > CLIMATE_DELTA_HIGH_THRESHOLD_X10) {
                    climate.normal_speed = CLIMATE_SPEED_HIGH_PERCENT;
                } else if (delta_x10 > CLIMATE_DELTA_MEDIUM_THRESHOLD_X10) {
                    climate.normal_speed = CLIMATE_SPEED_MEDIUM_PERCENT;
                } else if (delta_x10 < CLIMATE_DELTA_LOW_THRESHOLD_X10) {
                    climate.normal_speed = CLIMATE_SPEED_LOW_PERCENT;
                } else if (previous.normal_speed >= CLIMATE_SPEED_MEDIUM_PERCENT) {
                    climate.normal_speed = CLIMATE_SPEED_MEDIUM_PERCENT;
                } else {
                    climate.normal_speed = CLIMATE_SPEED_LOW_PERCENT;
                }

                climate.speed = climate.normal_speed;
                if (op_mode == OPERATION_ECO) {
                    climate.speed = (unsigned char)
                        (((unsigned int)climate.normal_speed * ECO_POWER_PERCENT + 50U) / 100U);
                }
            }

            gpio_pin_write_logic(&status_led,
                (climate.mode == FAN_STOP) ? GPIO_LOW : GPIO_HIGH);
        }

        /* 6. Apply the fan direction and speed only when they change. */
        if ((climate.mode != previous.mode) || (climate.speed != previous.speed)) {
            if ((fault_time > 0U) || (climate.mode == FAN_STOP)) {
                DC_Stop(DC_MOTOR_B);
            } else {
                if ((previous.mode != FAN_STOP) && (climate.mode != previous.mode)) {
                    DC_Stop(DC_MOTOR_B);
                    _delay_ms(MOTOR_DIRECTION_DEADTIME_MS);
                }

                if (climate.mode == FAN_HEATING) {
                    DC_Start(DC_MOTOR_B, DIRECTION_CW, climate.speed);
                } else {
                    DC_Start(DC_MOTOR_B, DIRECTION_CCW, climate.speed);
                }
            }
            previous = climate;
        }

        /* 7. Send the status to the Serial Monitor every second. */
        if (temp_updated != 0U) {
            text_size = (unsigned char)sprintf(
                text,
                "T=%u.%uC SP=%u ADC=%u FAN=%s MODE=%s SPEED=%u SENSOR=%s\r\n",
                temp_x10 / 10U, temp_x10 % 10U, (unsigned int)setpoint,
                LM35_GetLastADC(),
                (climate.mode == FAN_HEATING) ? "HEAT" :
                (climate.mode == FAN_COOLING) ? "COOL" : "STOP",
                (op_mode == OPERATION_ECO) ? "ECO" : "NORMAL",
                (unsigned int)climate.speed,
                (fault_time == 0U) ? "OK" :
                (fault_confirmed != 0U) ? "FAULT" : "PENDING");
            Uart_SendString(text, text_size);
        }

        /* 8. Update the LCD every 250 ms. */
        if ((lcd_ok != 0U) && (lcd_time >= LCD_UPDATE_INTERVAL_MS)) {
            lcd_time = 0U;

            if (fault_confirmed != 0U) {
                LCD_I2C_WriteLine(1U, "SENSOR ERROR");
                LCD_I2C_WriteLine(2U, "CHECK SENSOR");
            } else {
                sprintf(text, "T:%3u.%uC SP:%02uC",
                        last_temp_x10 / 10U, last_temp_x10 % 10U,
                        (unsigned int)setpoint);
                LCD_I2C_WriteLine(1U, text);

                if (digit_count > 0U) {
                    sprintf(text, "SET:%uC #OK *CLR", (unsigned int)input_value);
                } else {
                    sprintf(text, "%-4s %c %3u%%",
                            (climate.mode == FAN_HEATING) ? "HEAT" :
                            (climate.mode == FAN_COOLING) ? "COOL" : "STOP",
                            (op_mode == OPERATION_ECO) ? 'E' : 'N',
                            (unsigned int)climate.speed);
                }
                LCD_I2C_WriteLine(2U, text);
            }
        }
    }
}
