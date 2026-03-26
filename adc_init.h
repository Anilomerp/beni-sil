/*
 * adc_init.h
 *
 *  Created on: Aug 22, 2025
 *      Author: HASAN DURNA
 */

#ifndef __ADC_INIT_H__
#define __ADC_INIT_H__

#include "main.h"

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc3;

void MX_ADC1_Init(void);
void MX_ADC3_Init(void);

#endif /* __ADC_INIT_H__ */
