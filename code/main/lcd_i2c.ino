#include "lcd_i2c.h"


/* Common PCF8574 mapping: P0=RS, P1=RW, P2=E, P3=BL, P4..P7=D4..D7. */
#define LCD_PCF_RS             (1U << 0)
#define LCD_PCF_RW             (1U << 1)
#define LCD_PCF_ENABLE         (1U << 2)
#define LCD_PCF_BACKLIGHT      (1U << 3)
#define LCD_PCF_DATA_MASK      0xF0U

static unsigned char backlight_state = LCD_PCF_BACKLIGHT;

static unsigned char LCD_ExpanderWrite(unsigned char value)
{
    i2c_status_t status;
    status = I2C_Start();
    if (status != I2C_STATUS_OK) {
        I2C_Stop();
        return 0U;
    }
    status = I2C_SendAddress(LCD_I2C_ADDRESS, 0U);
    if (status != I2C_STATUS_OK) {
        I2C_Stop();
        return 0U;
    }
    status = I2C_WriteByte((unsigned char)(value | backlight_state));
    I2C_Stop();
    return (status == I2C_STATUS_OK) ? 1U : 0U;
}

static unsigned char LCD_WriteNibble(unsigned char nibble, unsigned char rs)
{
    unsigned char output = (unsigned char)(nibble & LCD_PCF_DATA_MASK);
    if (rs != 0U) {
        output |= LCD_PCF_RS;
    }
    output &= (unsigned char)~LCD_PCF_RW;
    if (LCD_ExpanderWrite((unsigned char)(output | LCD_PCF_ENABLE)) == 0U) {
        return 0U;
    }
    return LCD_ExpanderWrite(output);
}

static unsigned char LCD_WriteByte(unsigned char value, unsigned char rs)
{
    if (LCD_WriteNibble((unsigned char)(value & 0xF0U), rs) == 0U) {
        return 0U;
    }
    return LCD_WriteNibble((unsigned char)((value << 4) & 0xF0U), rs);
}

static unsigned char LCD_SendCommand(unsigned char command)
{
    unsigned char result = LCD_WriteByte(command, 0U);
    if ((command == 0x01U) || (command == 0x02U)) {
        _delay_ms(2);
    }
    return result;
}

unsigned char LCD_I2C_Init(void)
{
    _delay_ms(50);
    backlight_state = LCD_PCF_BACKLIGHT;
    if (LCD_ExpanderWrite(0U) == 0U) return 0U;

    /* HD44780 initialization in 4-bit mode through PCF8574. */
    if (LCD_WriteNibble(0x30U, 0U) == 0U) return 0U;
    _delay_ms(5);
    if (LCD_WriteNibble(0x30U, 0U) == 0U) return 0U;
    _delay_ms(1);
    if (LCD_WriteNibble(0x30U, 0U) == 0U) return 0U;
    _delay_ms(1);
    if (LCD_WriteNibble(0x20U, 0U) == 0U) return 0U;

    if (LCD_SendCommand(0x28U) == 0U) return 0U;
    if (LCD_SendCommand(0x08U) == 0U) return 0U;
    if (LCD_SendCommand(0x01U) == 0U) return 0U;
    if (LCD_SendCommand(0x06U) == 0U) return 0U;
    if (LCD_SendCommand(0x0CU) == 0U) return 0U;
    return 1U;
}

void LCD_I2C_Clear(void)
{
    (void)LCD_SendCommand(0x01U);
}

void LCD_I2C_SetCursor(unsigned char row, unsigned char column)
{
    unsigned char address;

    if ((row < 1U) || (row > LCD_ROWS) ||
        (column < 1U) || (column > LCD_COLUMNS)) {
        return;
    }

    address = (row == 1U)
        ? (unsigned char)(column - 1U)
        : (unsigned char)(0x40U + column - 1U);
    (void)LCD_SendCommand((unsigned char)(0x80U | address));
}

void LCD_I2C_WriteChar(char value)
{
    (void)LCD_WriteByte((unsigned char)value, 1U);
}

void LCD_I2C_WriteString(const char *text)
{
    while (*text != '\0') {
        LCD_I2C_WriteChar(*text++);
    }
}

void LCD_I2C_WriteLine(unsigned char row, const char *text)
{
    unsigned char column;

    if ((row < 1U) || (row > LCD_ROWS)) {
        return;
    }

    LCD_I2C_SetCursor(row, 1U);
    for (column = 0U; column < LCD_COLUMNS; column++) {
        LCD_I2C_WriteChar((*text != '\0') ? *text++ : ' ');
    }
}

void LCD_I2C_Backlight(unsigned char enabled)
{
    backlight_state = (enabled != 0U) ? LCD_PCF_BACKLIGHT : 0U;
    (void)LCD_ExpanderWrite(0U);
}
