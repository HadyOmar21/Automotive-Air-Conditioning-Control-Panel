#ifndef ADC_H
#define ADC_H

#include <avr/io.h>

void ADC_Init(void);
unsigned int ADC_ReadChannel(unsigned char channel);

#endif
