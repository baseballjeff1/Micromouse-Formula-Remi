
#include "irSensor.h"


extern ADC_HandleTypeDef hadc1;

float Front1_Factor = 1;
float Front2_Factor = 1;
float Right_Factor = 1;
float Left_Factor = 1;

static void ADC1_Select_CH9(void) {
	ADC_ChannelConfTypeDef sConfig = {0};

	sConfig.Channel = ADC_CHANNEL_9;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_7CYCLES_5;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
		Error_Handler();
}

static void ADC1_Select_CH8(void) {
	ADC_ChannelConfTypeDef sConfig = {0};

	sConfig.Channel = ADC_CHANNEL_8;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_7CYCLES_5;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
		Error_Handler();
}

static void ADC1_Select_CH5(void) {
	ADC_ChannelConfTypeDef sConfig = {0};

	sConfig.Channel = ADC_CHANNEL_5;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_7CYCLES_5;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
		Error_Handler();
}

static void ADC1_Select_CH4(void) {
	ADC_ChannelConfTypeDef sConfig = {0};

	sConfig.Channel = ADC_CHANNEL_4;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_7CYCLES_5;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
		Error_Handler();
}


float measure_dist(dist_t dist) {
	GPIO_TypeDef* emitter_port;
	uint16_t emitter_pin;
	GPIO_TypeDef *receiver_port;
	uint16_t receiver_pin;
	float adjustmentFactor = 1;

	switch(dist) {
		case DIST_FRONT1:
			emitter_port = EMIT_3_GPIO_Port;
			emitter_pin = EMIT_3_Pin;
			receiver_port = RECEIV_3_GPIO_Port;
			receiver_pin = RECEIV_3_Pin;
			adjustmentFactor = Front1_Factor;
			ADC1_Select_CH5();
			break;
		case DIST_FRONT2:
			emitter_port = EMIT_2_GPIO_Port;
			emitter_pin = EMIT_2_Pin;
			receiver_port = RECEIV_2_GPIO_Port;
			receiver_pin = RECEIV_2_Pin;
			adjustmentFactor = Front2_Factor;
			ADC1_Select_CH8();
			break;
		case DIST_LEFT:
			emitter_port = EMIT_1_GPIO_Port;
			emitter_pin = EMIT_1_Pin;
			receiver_port = RECEIV_1_GPIO_Port;
			receiver_pin = RECEIV_1_Pin;
			adjustmentFactor = Left_Factor;
			ADC1_Select_CH9();
			break;
		case DIST_RIGHT:
			emitter_port = EMIT_4_GPIO_Port;
			emitter_pin = EMIT_4_Pin;
			receiver_port = RECEIV_4_GPIO_Port;
			receiver_pin = RECEIV_4_Pin;
			adjustmentFactor = Right_Factor;
			ADC1_Select_CH4();
			break;
		default:
			break;
	}

	HAL_GPIO_WritePin(emitter_port, emitter_pin, GPIO_PIN_SET);
	HAL_Delay(5);

	HAL_ADC_Start(&hadc1);
	HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
	uint16_t adc_val = HAL_ADC_GetValue(&hadc1);
	HAL_ADC_Stop(&hadc1);

	HAL_GPIO_WritePin(emitter_port, emitter_pin, GPIO_PIN_RESET);

	float ret = (float)adc_val * adjustmentFactor;
	return ret;
}

// Assume mouse in the middle
void calibrateIR(){
	Front1_Factor = 100 / measure_dist(DIST_FRONT1);
	Front2_Factor = 100 / measure_dist(DIST_FRONT2);
	Right_Factor = 200 / measure_dist(DIST_RIGHT);
	Left_Factor = 200 / measure_dist(DIST_LEFT);
}




int wallFront() {
	// scans IR sensors to see if the front sensors read close enough to the wall
	float fdist1 = measure_dist(DIST_FRONT1);
	float fdist2 = measure_dist(DIST_FRONT2);
	float avgDist = (fdist1 + fdist2) /2;
	if (avgDist > 60)
		return 1;

	return 0;
}

int wallLeft() {
	// scans only left IR sensor to see if the left wall is detectable
	if (measure_dist(DIST_LEFT) > 100)
		return 1;

	return 0;
}

int wallRight() {
	// scans only right IR sensor to see if the right wall is
	if (measure_dist(DIST_RIGHT) > 100)
		return 1;

	return 0;
}
