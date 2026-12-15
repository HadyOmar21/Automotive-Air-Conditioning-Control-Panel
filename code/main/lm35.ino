#include "lm35.h"

static unsigned int last_adc_value = 0U;
static unsigned int last_voltage_mv = 0U;
static unsigned int last_adc_spread = 0U;

void LM35_Init(void)
{
    (void)ADC_ReadChannel(LM35_ADC_CHANNEL);
}

unsigned int LM35_ReadTemperatureX10(void)
{
    unsigned long adc_sum = 0UL;
    unsigned int sample_value;
    unsigned int sample_min = 1023U;
    unsigned int sample_max = 0U;
    unsigned char sample;

    /* Discard first conversion and average subsequent samples. */
    (void)ADC_ReadChannel(LM35_ADC_CHANNEL);

    for (sample = 0U; sample < LM35_AVERAGE_SAMPLES; sample++) {
        sample_value = ADC_ReadChannel(LM35_ADC_CHANNEL);
        adc_sum += sample_value;
        if (sample_value < sample_min) sample_min = sample_value;
        if (sample_value > sample_max) sample_max = sample_value;
    }

    last_adc_value = (unsigned int)((adc_sum + (LM35_AVERAGE_SAMPLES / 2U)) /
                                    LM35_AVERAGE_SAMPLES);
    last_adc_spread = (unsigned int)(sample_max - sample_min);
    /* LM35 produces 10 mV per degree C; mV equals temperature in 0.1 C units. */
    last_voltage_mv = (unsigned int)(((unsigned long)last_adc_value * ADC_REFERENCE_MV + 511UL) / 1023UL);
    return last_voltage_mv;
}

unsigned int LM35_GetLastADC(void)
{
    return last_adc_value;
}

unsigned int LM35_GetLastVoltageMv(void)
{
    return last_voltage_mv;
}


unsigned int LM35_GetLastADCSpread(void)
{
    return last_adc_spread;
}
