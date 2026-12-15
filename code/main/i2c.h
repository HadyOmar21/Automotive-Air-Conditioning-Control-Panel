#ifndef I2C_H
#define I2C_H

#include <avr/io.h>

typedef enum {
    I2C_STATUS_OK = 0U,
    I2C_STATUS_START_ERROR,
    I2C_STATUS_ADDRESS_NACK,
    I2C_STATUS_DATA_NACK
} i2c_status_t;

void I2C_Init(void);
i2c_status_t I2C_Start(void);
i2c_status_t I2C_SendAddress(unsigned char address_7bit, unsigned char read_not_write);
i2c_status_t I2C_WriteByte(unsigned char data);
unsigned char I2C_ReadByte(unsigned char send_ack);
void I2C_Stop(void);

#endif
