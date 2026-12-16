#ifndef DC_MOTOR_H
#define DC_MOTOR_H

#include "project_config.h"
#include "hal_gpio.h"
#include "pwm.h"

/* L298N bridge B is used for the single DC fan or motor. */
#define DC_MOTOR_B 0U

typedef enum
{
    DIRECTION_CW = 0U,
    DIRECTION_CCW
} tenuDirection;

void DC_Init(void);
void DC_Start(unsigned char MotorID, tenuDirection Direction, unsigned char Speed);
void DC_Stop(unsigned char MotorID);
/* Report the exact 8-bit PWM command corresponding to a speed percentage. */
unsigned char DC_GetPwmDuty(unsigned char Speed);

#endif
