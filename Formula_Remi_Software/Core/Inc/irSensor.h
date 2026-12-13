/*
 * irSensor.h
 *
 *  Created on: Apr 24, 2025
 *      Author: jeffreyfrederick
 */
#include "stm32f1xx_hal.h"
#include "main.h"

#ifndef SRC_IRSENSOR_H_
#define SRC_IRSENSOR_H_


typedef enum {
	DIST_LEFT,
	DIST_RIGHT,
	DIST_FRONT1,
	DIST_FRONT2
} dist_t;

static void ADC_Select_CH9(void);

static void ADC_Select_CH8(void);

static void ADC_Select_CH5(void);

static void ADC_Select_CH4(void);


float measure_dist(dist_t dist);


int wallFront();

int wallLeft();

int wallRight();

void calibrateIR();

#endif /* SRC_IRSENSOR_H_ */
