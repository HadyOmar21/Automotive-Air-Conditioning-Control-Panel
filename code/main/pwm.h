#ifndef PWM_H
#define PWM_H

#include "project_config.h"
#include <avr/io.h>

/* Channel numbering retained from the supplied classroom PWM driver. */
#define PWM0_CH  0U  /* Timer0 OC0A = D6 (unused; Timer0 left unchanged) */
#define PWM1_CH  1U  /* Timer0 OC0B = D5 (unused; Timer0 left unchanged) */
#define PWM2_CH  2U  /* Timer1 OC1A = D9: used for L298N ENB */
#define PWM3_CH  3U  /* Timer1 OC1B = D10: not used (Keypad column) */
#define PWM4_CH  4U  /* Timer2 OC2A = D11: not used (Keypad column) */
#define PWM5_CH  5U  /* Timer2 OC2B = D3: not used (L298N IN4) */

typedef enum
{
    PWM_MODE_FAST = 0,
    PWM_MODE_PHASE_CORRECT
} tenuPwmMode;

void Pwm_InitChannel(unsigned char Channel, tenuPwmMode Mode);
void Pwm_StartChannel(unsigned char Channel);
void Pwm_StopChannel(unsigned char Channel);
void Pwm_Init(void);
/* DutyCycle is an 8-bit raw value: 0 = 0%, 255 = 100%. */
void Pwm_SetDutyCycle(unsigned char Channel, unsigned char DutyCycle);

#endif
