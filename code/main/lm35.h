#ifndef LM35_H
#define LM35_H
#include "adc.h"
#include "project_config.h"


void LM35_Init(void);
unsigned int LM35_ReadTemperatureX10(void);
unsigned int LM35_GetLastADC(void);
unsigned int LM35_GetLastADCSpread(void);
unsigned int LM35_GetLastVoltageMv(void);

#endif
