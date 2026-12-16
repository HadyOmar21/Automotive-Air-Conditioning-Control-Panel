#include "pwm.h"

/*
 * PWM driver adapted from the supplied classroom PWM interface.
 * The L298N ENB pin is connected to Arduino D9 / ATmega328P OC1A.
 * Timer1 is configured for 8-bit Fast PWM (mode 5) with prescaler 8:
 * F_PWM = 16 MHz / (8 * 256) = 7.8125 kHz.
 *
 * Timer0 is not used by this application.
 */

void Pwm_InitChannel(unsigned char Channel, tenuPwmMode Mode)
{
    if (Channel == PWM2_CH)
    {
        /* OC1A is PB1 / Arduino D9. */
        DDRB |= (1U << DDB1);

        /* Disconnect OC1A while configuring the timer. */
        TCCR1A &= (unsigned char)~((1U << COM1A1) | (1U << COM1A0));

        /* Clear waveform-generation and clock-select bits. */
        TCCR1A &= (unsigned char)~((1U << WGM11) | (1U << WGM10));
        TCCR1B &= (unsigned char)~((1U << WGM13) | (1U << WGM12) |
                                   (1U << CS12) | (1U << CS11) | (1U << CS10));

        /* 8-bit Fast PWM = mode 5; Phase Correct PWM = mode 1. */
        TCCR1A |= (1U << WGM10);
        if (Mode == PWM_MODE_FAST)
        {
            TCCR1B |= (1U << WGM12);
        }

        /* Timer1 prescaler = 8. */
        TCCR1B |= (1U << CS11);

        OCR1A = 0U;
        PORTB &= (unsigned char)~(1U << PORTB1);
    }
}

void Pwm_StartChannel(unsigned char Channel)
{
    if (Channel == PWM2_CH)
    {
        /* Non-inverting PWM output on OC1A. */
        TCCR1A &= (unsigned char)~(1U << COM1A0);
        TCCR1A |= (1U << COM1A1);
    }
}

void Pwm_StopChannel(unsigned char Channel)
{
    if (Channel == PWM2_CH)
    {
        /* Disconnect OC1A and hold ENB LOW. */
        TCCR1A &= (unsigned char)~((1U << COM1A1) | (1U << COM1A0));
        PORTB &= (unsigned char)~(1U << PORTB1);
    }
}

void Pwm_Init(void)
{
    Pwm_InitChannel((unsigned char)MOTOR_B_PWM_CHANNEL, PWM_MODE_FAST);
    Pwm_StopChannel((unsigned char)MOTOR_B_PWM_CHANNEL);
}

void Pwm_SetDutyCycle(unsigned char Channel, unsigned char DutyCycle)
{
    if (Channel == PWM2_CH)
    {
        if (DutyCycle == 0U)
        {
            OCR1A = 0U;
            Pwm_StopChannel(Channel);
        }
        else if (DutyCycle == 255U)
        {
            /* Exact 100% duty: use a steady HIGH level on ENB. */
            Pwm_StopChannel(Channel);
            PORTB |= (1U << PORTB1);
        }
        else
        {
            OCR1A = DutyCycle;
            Pwm_StartChannel(Channel);
        }
    }
}
