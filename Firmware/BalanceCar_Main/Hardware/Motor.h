#ifndef MOTOR_H
#define MOTOR_H

void Direction_GPIO_Init(void);
void Motor_Init(void);
void Motor_SetPWM(int8_t n, int8_t PWM);

#endif

