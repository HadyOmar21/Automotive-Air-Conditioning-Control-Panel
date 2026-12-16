#ifndef KEYPAD_H
#define KEYPAD_H

#include "hal_gpio.h"
#include "project_config.h"

#define KEYPAD_ROW_COUNT       4U
#define KEYPAD_COLUMN_COUNT    4U

typedef struct {
    pin_config_t rows[KEYPAD_ROW_COUNT];
    pin_config_t columns[KEYPAD_COLUMN_COUNT];
} keypad_t;

void Keypad_Init(const keypad_t *keypad);
char Keypad_GetKey(const keypad_t *keypad);
char Keypad_GetKeyEvent(const keypad_t *keypad);

#endif
