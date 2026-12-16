#include "dc_motor.h"

/*
 * Same direction logic as the supplied classroom DC motor driver:
 * MotorArray[MotorID][0] = IN3
 * MotorArray[MotorID][1] = IN4
 * CW  : IN3=HIGH, IN4=LOW
 * CCW : IN3=LOW,  IN4=HIGH
 * STOP: IN3=HIGH, IN4=HIGH
 *
 * This assessment uses one DC fan/motor on L298N bridge B (MotorID = 0).
 * Speed is applied separately to ENB through PWM2_CH (D9 / OC1A).
 */
static unsigned char motor_active = 0U;
static tenuDirection active_direction = DIRECTION_CW;

static const pin_config_t MotorArray[1][2] =
{
    {
        { PORTD_INDEX, GPIO_PIN2, GPIO_DIRECTION_OUTPUT, GPIO_HIGH }, /* L298N IN3: D2 */
        { PORTD_INDEX, GPIO_PIN3, GPIO_DIRECTION_OUTPUT, GPIO_HIGH }  /* L298N IN4: D3 */
    }
};

unsigned char DC_GetPwmDuty(unsigned char Speed)
{
    if (Speed > 100U)
    {
        Speed = 100U;
    }

    /* Rounded linear mapping: 60% -> 153, 80% -> 204, 100% -> 255.
     * A larger requested percentage can therefore never produce a lower
     * PWM duty value due to integer truncation.
     */
    return (unsigned char)((((unsigned int)Speed * 255U) + 50U) / 100U);
}

void DC_Init(void)
{
    gpio_pin_initialize(&MotorArray[DC_MOTOR_B][0]);
    gpio_pin_initialize(&MotorArray[DC_MOTOR_B][1]);

    /* Initialize the single PWM channel connected to L298N ENB. */
    Pwm_Init();
    motor_active = 0U;
    DC_Stop(DC_MOTOR_B);
}

void DC_Start(unsigned char MotorID, tenuDirection Direction, unsigned char Speed)
{
    if ((MotorID != DC_MOTOR_B) ||
        ((Direction != DIRECTION_CW) && (Direction != DIRECTION_CCW)))
    {
        return;
    }

    if (Speed == 0U)
    {
        DC_Stop(MotorID);
        return;
    }

    /* If the motor is already running in this direction, update PWM directly.
     * Do not repeat the startup boost during ordinary fuzzy-speed adjustments.
     */
    if ((motor_active != 0U) && (active_direction == Direction))
    {
        Pwm_SetDutyCycle((unsigned char)MOTOR_B_PWM_CHANNEL, DC_GetPwmDuty(Speed));
        return;
    }

    /* New start or direction reversal: disable bridge, select direction,
     * apply one short starting pulse, then use the requested fan speed.
     */
    Pwm_SetDutyCycle((unsigned char)MOTOR_B_PWM_CHANNEL, 0U);
    if (Direction == DIRECTION_CW)
    {
        gpio_pin_write_logic(&MotorArray[MotorID][0], GPIO_HIGH);
        gpio_pin_write_logic(&MotorArray[MotorID][1], GPIO_LOW);
    }
    else
    {
        gpio_pin_write_logic(&MotorArray[MotorID][0], GPIO_LOW);
        gpio_pin_write_logic(&MotorArray[MotorID][1], GPIO_HIGH);
    }

    active_direction = Direction;
    motor_active = 1U;
    Pwm_SetDutyCycle((unsigned char)MOTOR_B_PWM_CHANNEL, 255U);
    _delay_ms(MOTOR_STARTUP_BOOST_MS);
    Pwm_SetDutyCycle((unsigned char)MOTOR_B_PWM_CHANNEL, DC_GetPwmDuty(Speed));
}

void DC_Stop(unsigned char MotorID)
{
    if (MotorID != DC_MOTOR_B)
    {
        return;
    }

    /* Disable ENB and preserve the original classroom STOP state. */
    Pwm_SetDutyCycle((unsigned char)MOTOR_B_PWM_CHANNEL, 0U);
    motor_active = 0U;
    gpio_pin_write_logic(&MotorArray[MotorID][0], GPIO_HIGH);
    gpio_pin_write_logic(&MotorArray[MotorID][1], GPIO_HIGH);
}
