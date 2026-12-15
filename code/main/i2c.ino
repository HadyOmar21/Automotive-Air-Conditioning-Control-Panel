#include "i2c.h"
#include "project_config.h"

#define I2C_STATUS_MASK       0xF8U
#define I2C_START_SENT        0x08U
#define I2C_REP_START_SENT    0x10U
#define I2C_SLAW_ACK          0x18U
#define I2C_SLAR_ACK          0x40U
#define I2C_DATA_ACK          0x28U

static void I2C_WaitForFlag(void)
{
    while ((TWCR & (1U << TWINT)) == 0U) { }
}

void I2C_Init(void)
{
    /* Standard mode, prescaler = 1. */
    TWSR &= (unsigned char)~((1U << TWPS1) | (1U << TWPS0));
    TWBR = (unsigned char)(((F_CPU / I2C_CLOCK_HZ) - 16UL) / 2UL);
    TWCR = (1U << TWEN);
}

i2c_status_t I2C_Start(void)
{
    unsigned char status;
    TWCR = (1U << TWINT) | (1U << TWSTA) | (1U << TWEN);
    I2C_WaitForFlag();
    status = (unsigned char)(TWSR & I2C_STATUS_MASK);
    return ((status == I2C_START_SENT) || (status == I2C_REP_START_SENT))
           ? I2C_STATUS_OK : I2C_STATUS_START_ERROR;
}

i2c_status_t I2C_SendAddress(unsigned char address_7bit, unsigned char read_not_write)
{
    unsigned char status;
    TWDR = (unsigned char)((address_7bit << 1) | (read_not_write ? 1U : 0U));
    TWCR = (1U << TWINT) | (1U << TWEN);
    I2C_WaitForFlag();
    status = (unsigned char)(TWSR & I2C_STATUS_MASK);
    if (((read_not_write == 0U) && (status == I2C_SLAW_ACK)) ||
        ((read_not_write != 0U) && (status == I2C_SLAR_ACK))) {
        return I2C_STATUS_OK;
    }
    return I2C_STATUS_ADDRESS_NACK;
}

i2c_status_t I2C_WriteByte(unsigned char data)
{
    unsigned char status;
    TWDR = data;
    TWCR = (1U << TWINT) | (1U << TWEN);
    I2C_WaitForFlag();
    status = (unsigned char)(TWSR & I2C_STATUS_MASK);
    return (status == I2C_DATA_ACK) ? I2C_STATUS_OK : I2C_STATUS_DATA_NACK;
}

unsigned char I2C_ReadByte(unsigned char send_ack)
{
    TWCR = (1U << TWINT) | (1U << TWEN) |
           ((send_ack != 0U) ? (1U << TWEA) : 0U);
    I2C_WaitForFlag();
    return TWDR;
}

void I2C_Stop(void)
{
    TWCR = (1U << TWINT) | (1U << TWEN) | (1U << TWSTO);
    while ((TWCR & (1U << TWSTO)) != 0U) { }
}
