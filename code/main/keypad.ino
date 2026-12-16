#include "keypad.h"

/* Key order is retained from the supplied Microchip keypad driver. */
static const char key_map[KEYPAD_ROW_COUNT][KEYPAD_COLUMN_COUNT] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

void Keypad_Init(const keypad_t *keypad)
{
    unsigned char index;

    for (index = 0U; index < KEYPAD_ROW_COUNT; index++) {
        gpio_pin_initialize(&keypad->rows[index]);
        gpio_pin_write_logic(&keypad->rows[index], GPIO_HIGH);
    }

    /* Column inputs use internal pull-ups; a pressed key reads LOW. */
    for (index = 0U; index < KEYPAD_COLUMN_COUNT; index++) {
        gpio_pin_initialize(&keypad->columns[index]);
    }
}

char Keypad_GetKey(const keypad_t *keypad)
{
    unsigned char row;
    unsigned char column;
    logic_t column_state;

    for (row = 0U; row < KEYPAD_ROW_COUNT; row++) {
        gpio_pin_write_logic(&keypad->rows[row], GPIO_HIGH);
    }

    for (row = 0U; row < KEYPAD_ROW_COUNT; row++) {
        gpio_pin_write_logic(&keypad->rows[row], GPIO_LOW);
        _delay_ms(1); /* Allow row/column signals to settle. */

        for (column = 0U; column < KEYPAD_COLUMN_COUNT; column++) {
            gpio_pin_read_logic(&keypad->columns[column], &column_state);
            if (column_state == GPIO_LOW) {
                gpio_pin_write_logic(&keypad->rows[row], GPIO_HIGH);
                return key_map[row][column];
            }
        }
        gpio_pin_write_logic(&keypad->rows[row], GPIO_HIGH);
    }

    return '\0';
}


/*
 * Return a key only after it has remained stable for the configured number
 * of scans. A stable release is also required before the next press event,
 * which prevents one physical press from being reported more than once.
 * The main loop adds a 20 ms delay after this scan; the scan itself takes
 * approximately 1-4 ms depending on the row where a key is detected.
 */
char Keypad_GetKeyEvent(const keypad_t *keypad)
{
    static char candidate_key = '\0';
    static char stable_key = '\0';
    static unsigned char stable_count = 0U;
    char raw_key = Keypad_GetKey(keypad);

    if (raw_key != candidate_key) {
        candidate_key = raw_key;
        stable_count = 1U;
    } else if (stable_count < KEYPAD_DEBOUNCE_SAMPLES) {
        stable_count++;
    }

    if ((stable_count >= KEYPAD_DEBOUNCE_SAMPLES) &&
        (stable_key != candidate_key)) {
        stable_key = candidate_key;
        if (stable_key != '\0') {
            return stable_key;
        }
    }

    return '\0';
}
