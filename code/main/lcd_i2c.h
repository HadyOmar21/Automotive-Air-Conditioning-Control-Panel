#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "i2c.h"
#include "project_config.h"

unsigned char LCD_I2C_Init(void);
void LCD_I2C_Clear(void);
void LCD_I2C_SetCursor(unsigned char row, unsigned char column);
void LCD_I2C_WriteChar(char value);
void LCD_I2C_WriteString(const char *text);
void LCD_I2C_WriteLine(unsigned char row, const char *text);
void LCD_I2C_Backlight(unsigned char enabled);

#endif
