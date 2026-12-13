#include "main.h"

#ifndef INC_MOTORS_H_
#define INC_MOTORS_H_

#define MAX_PWM 250
#define MIN_PWM 150
#define ENCODER_MAX 65536

#define MOTOR_LEFT  0
#define MOTOR_RIGHT 1

#define FORWARD     0
#define BACKWARD    1

// Mouse Properties (Adjust These)
#define R 0.016// Wheel Radius (m)
#define L 0.090
#define encRes 360

#define PI 3.14159265

void turnLeft();

void turnRight();

void turnAround();

void moveForward();

void turnLeft(); // 90 degree turn left

int encoderDiff(uint16_t newVal, uint16_t oldVal);
void turnDegrees(float degrees, int direction, int thresh);
void turnDegrees2(float degrees, int direction);

void moveForward(int leftVal, int rightVal);
void moveForwardX(float meters);
void moveForwardX2(float meters, float currSpeed);

int clampPWM(int pwm);
void changePWM(int mName, int value); // Value between 0-1000

extern uint16_t enc_left;
extern uint16_t enc_right;
extern uint16_t prev_enc_left;
extern uint16_t prev_enc_right;

extern volatile float x;
extern volatile float y;
extern volatile float theta;
extern volatile float vel;
extern volatile float omega;
extern float expectedTheta;

#endif /* INC_MOTORS_H_ */
