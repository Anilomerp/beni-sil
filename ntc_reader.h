/*
 * ntc_reader.h
 *
 *  Created on: Aug 22, 2025
 *      Author: HASAN DURNA
 */

#ifndef NTC_READER_H
#define NTC_READER_H

#include "main.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NTC_COUNT				20
#define NTC_ADC1_COUNT          13
#define NTC_ADC3_COUNT          7

#define NTC_BALANCE_RESISTOR    10000.0f
#define NTC_BETA_COEFFICIENT    3976.0f
#define NTC_REF_RESISTANCE      10000.0f
#define NTC_REF_TEMPERATURE_C   25.0f
#define NTC_TOLERANCE           0.025f
#define ADC_VREF                3.3f
#define ADC_MAX_VALUE           65535.0f

bool     NTC_Module_Init(void);
void     NTC_Read_All(uint16_t *values);
float    NTC_ConvertADCtoResistance(uint16_t adc_val);
float    NTC_ConvertResistanceToTempC(float resistance);
void     NTC_Read_Temperatures(int *temps);  // DEĞİŞİKLİK: float * → int *

int      NTC_GetMinTemperature(void);        // DEĞİŞİKLİK: float → int
int      NTC_GetMaxTemperature(void);       // DEĞİŞİKLİK: float → int

#endif
