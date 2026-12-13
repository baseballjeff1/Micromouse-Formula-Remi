#include "motors.h"
#include "irSensor.h"

// Move this to a different file eventually (and Fix implementation)
void motorStart(int mName, int dir) {
    if (mName == MOTOR_LEFT) {
        HAL_GPIO_WritePin(M1_FWD_GPIO_Port, M1_FWD_Pin, dir);
        HAL_GPIO_WritePin(M1_BACK_GPIO_Port, M1_BACK_Pin, !dir);
    } else if (mName == MOTOR_RIGHT) {
        HAL_GPIO_WritePin(M2_FWD_GPIO_Port, M2_FWD_Pin, dir);
        HAL_GPIO_WritePin(M2_BACK_GPIO_Port, M2_BACK_Pin, !dir);
    }
}

void motorStop(int mName) {
    if (mName == MOTOR_LEFT) {
        HAL_GPIO_WritePin(M1_FWD_GPIO_Port, M1_FWD_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(M1_BACK_GPIO_Port, M1_BACK_Pin, GPIO_PIN_RESET);
    } else if (mName == MOTOR_RIGHT) {
        HAL_GPIO_WritePin(M2_FWD_GPIO_Port, M2_FWD_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(M2_BACK_GPIO_Port, M2_BACK_Pin, GPIO_PIN_RESET);
    }
}

void motorReset(){
	motorStop(MOTOR_LEFT);
	motorStop(MOTOR_RIGHT);
}

void moveForward(int leftVal, int rightVal) {
	// moves the mouse forward by 1 cell
	HAL_GPIO_WritePin(M1_FWD_GPIO_Port, M1_FWD_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(M1_BACK_GPIO_Port, M1_BACK_Pin, GPIO_PIN_RESET);

	HAL_GPIO_WritePin(M2_FWD_GPIO_Port, M2_FWD_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(M2_BACK_GPIO_Port, M2_BACK_Pin, GPIO_PIN_RESET);

    TIM2->CCR3 = fabsf(leftVal);
    TIM2->CCR4 = fabsf(rightVal);
}

void moveBackward(int leftVal, int rightVal) {
	// moves the mouse forward by 1 cell
	HAL_GPIO_WritePin(M1_FWD_GPIO_Port, M1_FWD_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(M1_BACK_GPIO_Port, M1_BACK_Pin, GPIO_PIN_SET);

	HAL_GPIO_WritePin(M2_FWD_GPIO_Port, M2_FWD_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M2_BACK_GPIO_Port, M2_BACK_Pin, GPIO_PIN_SET);

    TIM2->CCR3 = fabsf(leftVal);
    TIM2->CCR4 = fabsf(rightVal );
}



void brake() {
    // Immediately reverse both motors
    HAL_GPIO_WritePin(M1_FWD_GPIO_Port, M1_FWD_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M1_BACK_GPIO_Port, M1_BACK_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(M2_FWD_GPIO_Port, M2_FWD_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M2_BACK_GPIO_Port, M2_BACK_Pin, GPIO_PIN_SET);

    // Apply reverse PWM at 200 (safe but strong)
    TIM2->CCR3 = 200;
    TIM2->CCR4 = 200;

    // Hold briefly to counter inertia
    HAL_Delay(50);  // 50–70 ms works well for sudden braking

    // Full stop
    TIM2->CCR3 = 0;
    TIM2->CCR4 = 0;

    HAL_GPIO_WritePin(M1_BACK_GPIO_Port, M1_BACK_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(M2_BACK_GPIO_Port, M2_BACK_Pin, GPIO_PIN_RESET);
}

void changePWM(int mName, int value){
	if(mName == MOTOR_LEFT){
		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, value);
	}
	else if(mName == MOTOR_RIGHT){
		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, value);
	}
}


int clampPWM(int pwm){
	if (pwm > MAX_PWM) return MAX_PWM;
	if (pwm < MIN_PWM) return MIN_PWM;
	return pwm;
}

int encoderDiff(uint16_t newVal, uint16_t oldVal) {
    int diff = (int)newVal - (int)oldVal;
    if (diff > ENCODER_MAX / 2) {
        diff -= (ENCODER_MAX + 1);
    } else if (diff < -ENCODER_MAX / 2) {
        diff += (ENCODER_MAX + 1);
    }
    return diff;
}

void turnLeft(){
	turnDegrees(90, 1, 15);
	// expectedTheta += PI / 2;
//	moveForwardX(-0.07);
//	moveForwardX(0.0625);
}

void turnRight(){
	turnDegrees(90,0, 15);
//	moveForwardX(-0.07);
//	moveForwardX(0.0625);
}


void turnAround(){
	turnDegrees(210, 0, 0);
//	moveForwardX(-0.07);
//	moveForwardX(0.0625);

}


float baseSpeed = 200;
float prevLeftPWM = 200;
float prevRightPWM = 200;
float encI = 0.0f; // Reset after each straightaway
void moveForwardX(float meters) {
    float wheelCircumference = 2 * 3.14159f * 0.016f;
    float wheelRotations = fabsf(meters) / wheelCircumference;
    int targetTicks = (int)(2.1f * wheelRotations * 360); // Calibrate as needed

    int direction = (meters >= 0) ? 1 : -1;

    uint16_t leftStart = enc_left;
    uint16_t rightStart = enc_right;

    float wallI = 0.0f, lastWallError = 0.0f;
    float deltaT = 0.001f;

    // PID constants
    float Kp_wall = 1.0f, Ki_wall = 0.0f, Kd_wall = 0.0f;
    float Kp_enc = 50.0f, Ki_enc = 10.0f, Kd_enc = 25.0f;
    float prevEncoderError = 0;

    float leftPWM, rightPWM;

    const float IR_THRESHOLD = 150.0f;
    const float LEFT_IDEAL = 200.0f;
    const float RIGHT_IDEAL = 200.0f;

    if (direction == 1)
        moveForward(prevLeftPWM, prevRightPWM);
    else
        moveBackward(prevLeftPWM, prevRightPWM);

    while (1) {
        int leftTicks = direction * encoderDiff(enc_left, leftStart);
        int rightTicks = direction * encoderDiff(enc_right, rightStart);
        int avgTicks = (abs(leftTicks) + abs(rightTicks)) / 2;

        if (avgTicks >= targetTicks) break;

        float leftIR = measure_dist(DIST_LEFT);
        float rightIR = measure_dist(DIST_RIGHT);
        float wallError = 0.0f;

        if (leftIR > IR_THRESHOLD && rightIR > IR_THRESHOLD) {
        	// walls on both sides
            wallError = leftIR - rightIR;
        } else if (leftIR > IR_THRESHOLD) {
        	// walls on left side
            wallError = leftIR - LEFT_IDEAL;
        } else if (rightIR > IR_THRESHOLD) {
        	// walls on right side
            wallError = RIGHT_IDEAL - rightIR;
        } else {
            wallError = 0.0f;
        }

        float wallP = Kp_wall * wallError;
        wallI += Ki_wall * wallError * deltaT;
        float wallD = Kd_wall * (wallError - lastWallError) / deltaT;
        float wallCorrection = wallP + wallI + wallD;
        lastWallError = wallError;

        int16_t leftDelta = encoderDiff(enc_left, prev_enc_left);
        int16_t rightDelta = encoderDiff(enc_right, prev_enc_right);
        int encoderError = leftDelta - rightDelta;

        encI += encoderError * deltaT;
        float dEncoder = (encoderError - prevEncoderError) / deltaT;
        float encCorrection = Kp_enc * encoderError + Ki_enc * encI + Kd_enc * dEncoder;
        prevEncoderError = encoderError;

        prev_enc_left = enc_left;
        prev_enc_right = enc_right;

        leftPWM = baseSpeed - encCorrection - wallCorrection;
        rightPWM = baseSpeed + encCorrection + wallCorrection;

        leftPWM = clampPWM(leftPWM);
        rightPWM = clampPWM(rightPWM);

        if (direction == 1)
            moveForward(leftPWM, rightPWM);
        else
            moveBackward(leftPWM, rightPWM);

        HAL_Delay(1);  // 1 ms loop
    }

    prevLeftPWM = leftPWM;
    prevRightPWM = rightPWM;

    brake();  // Stop at the end
}


void turnDegrees(float degrees, int direction, int thresh) {
    float radians = degrees * (3.14159f / 180.0f);
    float turnCircumference = L * radians;
    float wheelRotations = turnCircumference / (2 * 3.14159f * R);
    int targetTicks = (int)(wheelRotations * encRes / 2);  // Each wheel contributes

    uint16_t leftStart = enc_left;
    uint16_t rightStart = enc_right;

    // PID constants (you can still tune these further)
    float Kp = 5.0f;
    float Kd = 0.5f;
    float lastError = 0.0f;

    int maxPWM = 255;
    int minPWM = 200;
    int brakingPWM = 220;
    int decelThreshold = thresh;  // Ticks before target to reverse brake

    int braking = 0;

    // Initial direction
    if (direction == 1) {
        motorStart(MOTOR_LEFT, FORWARD);
        motorStart(MOTOR_RIGHT, BACKWARD);
    } else {
        motorStart(MOTOR_LEFT, BACKWARD);
        motorStart(MOTOR_RIGHT, FORWARD);
    }

    while (1) {
        int leftTicks = encoderDiff(enc_left, leftStart);
        int rightTicks = encoderDiff(enc_right, rightStart);
        int avgTicks = (abs(leftTicks) + abs(rightTicks)) / 2;
        int remaining = targetTicks - avgTicks;

        if (remaining <= 0) break;

        // Brake near target
        if (!braking && remaining < decelThreshold) {
            braking = 1;
            // Reverse direction for brief deceleration
            if (direction == 1) {
                motorStart(MOTOR_LEFT, BACKWARD);
                motorStart(MOTOR_RIGHT, FORWARD);
            } else {
                motorStart(MOTOR_LEFT, FORWARD);
                motorStart(MOTOR_RIGHT, BACKWARD);
            }
        }

        // PID correction
        float error = (float)(leftTicks - rightTicks);
        float derivative = error - lastError;
        lastError = error;
        float correction = Kp * error + Kd * derivative;

        int pwmLeft, pwmRight;

        if (!braking) {
            pwmLeft = maxPWM - (int)correction;
            pwmRight = maxPWM + (int)correction;
        } else {
            pwmLeft = brakingPWM - (int)correction;
            pwmRight = brakingPWM + (int)correction;
        }

        // Clamp between minPWM and maxPWM
        if (pwmLeft < minPWM) pwmLeft = minPWM;
        if (pwmLeft > maxPWM) pwmLeft = maxPWM;
        if (pwmRight < minPWM) pwmRight = minPWM;
        if (pwmRight > maxPWM) pwmRight = maxPWM;

        changePWM(MOTOR_LEFT, pwmLeft);
        changePWM(MOTOR_RIGHT, pwmRight);

        for (volatile int i = 0; i < 10000; i++) __NOP();  // Small delay
    }

    motorReset();  // Stop both motors
}
