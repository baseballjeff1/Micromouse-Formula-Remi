#include "main.h"

#ifndef INC_PID_H_
#define INC_PID_H_

#define deltaT 0.01 // 10 ms
#define Kp_wall 300
#define Ki_wall 0.1
#define Kd_wall 0.5
#define Kp_enc 1.5

extern uint16_t enc_left;
extern uint16_t enc_right;
extern uint16_t prev_enc_left;
extern uint16_t prev_enc_right;

void swayControl(void);

#define MOTOR_LEFT  0
#define MOTOR_RIGHT 1


#endif /* INC_PID_H_ */
