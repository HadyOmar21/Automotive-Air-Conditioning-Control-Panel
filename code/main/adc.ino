#include "adc.h"

void ADC_Init(void)
{
    /* AVcc reference, right-adjusted result, ADC prescaler = 128. */
    ADMUX = (1U << REFS0);
    ADCSRA = (1U << ADEN) | (1U << ADPS2) | (1U << ADPS1) | (1U << ADPS0);
    ADCSRB = 0U;
    DIDR0 |= (1U << ADC0D);
}

unsigned int ADC_ReadChannel(unsigned char channel)
{
    if (channel > 5U) {
        return 0U;
    }

    ADMUX = (unsigned char)((ADMUX & 0xF0U) | (channel & 0x0FU));
    ADCSRA |= (1U << ADSC);
    while ((ADCSRA & (1U << ADSC)) != 0U) { }
    return ADC;
}
