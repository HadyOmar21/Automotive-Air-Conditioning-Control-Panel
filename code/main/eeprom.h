#ifndef EEPROM_H
#define EEPROM_H

#include <avr/io.h>

unsigned char EEPROM_ReadByte(unsigned int address);
void EEPROM_WriteByte(unsigned int address, unsigned char data);
void EEPROM_UpdateByte(unsigned int address, unsigned char data);

#endif
