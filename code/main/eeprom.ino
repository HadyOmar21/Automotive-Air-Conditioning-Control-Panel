
#include "eeprom.h"
#include <avr/interrupt.h>

#define EEPROM_BYTES 1024U

static void EEPROM_WaitReady(void)
{
    while ((EECR & (1U << EEPE)) != 0U) { }
}

unsigned char EEPROM_ReadByte(unsigned int address)
{
    if (address >= EEPROM_BYTES) return 0xFFU;

    EEPROM_WaitReady();

    EEAR = (unsigned short)address;
    EECR |= (1U << EERE);

    return EEDR;
}

void EEPROM_WriteByte(unsigned int address, unsigned char data)
{
    unsigned char saved_status;

    if (address >= EEPROM_BYTES) return;

    EEPROM_WaitReady();

    if (EEPROM_ReadByte(address) == data) return;

    EEAR = (unsigned short)address;
    EEDR = data;

    /* Start EEPROM writing */
    saved_status = SREG;
    cli();

    EECR |= (1U << EEMPE);
    EECR |= (1U << EEPE);

    SREG = saved_status;

    EEPROM_WaitReady();
}

void EEPROM_UpdateByte(unsigned int address, unsigned char data)
{
    EEPROM_WriteByte(address, data);
}
