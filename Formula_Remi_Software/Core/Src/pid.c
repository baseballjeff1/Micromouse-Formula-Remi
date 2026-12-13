#include "pid.h"
#include "irSensor.h"
#include "math.h"

float lastWallError = 0;
float wallP = 0; // Proportional
float wallI = 0; // Integral
float wallD = 0; // Derivative



void swayControl(){
	while(1){
		// Wall Correction
		float wallError = measure_dist(DIST_LEFT) - measure_dist(DIST_RIGHT);
		wallP = Kp_wall * wallError;
		wallI += wallError * 0.01f;
		wallD = (wallError - lastWallError) / deltaT;
		float wallCorrection = wallP + wallI + wallD;

		//Encoder Correction
		int16_t leftDeltaEnc = encoderDiff(enc_left, prev_enc_left);
		int16_t rightDeltaEnc = encoderDiff(enc_right, prev_enc_right);
		int encoderError = leftDeltaEnc - rightDeltaEnc;
		float encCorrection = Kp_enc * encoderError;

		wallCorrection = 0;
		float baseSpeed = 200; // Nominal Speed
		float leftPWM = baseSpeed - encCorrection - wallCorrection;
		float rightPWM = baseSpeed + encCorrection + wallCorrection;
		lastWallError = wallCorrection;

		leftPWM = clampPWM(leftPWM);
		rightPWM = clampPWM(rightPWM);

		changePWM(MOTOR_LEFT, leftPWM);
		changePWM(MOTOR_RIGHT, rightPWM);
	}

}




