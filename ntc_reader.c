/*
 * ntc_reader.c
 *
 *  Created on: Aug 22, 2025
 *      Author: HASAN DURNA
 */

#include "ntc_reader.h"
#include <math.h>

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc3;

static int ntc_min_temperature = 0;         // DEĞİŞİKLİK: float → int
static int ntc_max_temperature = 0;         // DEĞİŞİKLİK: float → int

bool NTC_Module_Init(void)
{
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
        return false;
    if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
            return false;
    return true;
}

void NTC_Read_All(uint16_t *values)
{

    HAL_ADC_Start(&hadc1);
    for (uint8_t i = 0; i < NTC_ADC1_COUNT; i++)
    {
        HAL_ADC_PollForConversion(&hadc1, 10);
        values[i] = HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);

    HAL_ADC_Start(&hadc3);
    for (uint8_t i = NTC_ADC1_COUNT; i < NTC_COUNT; i++)
    {
        HAL_ADC_PollForConversion(&hadc3, 10);
        values[i] = HAL_ADC_GetValue(&hadc3);
    }
    HAL_ADC_Stop(&hadc3);
}

float NTC_ConvertADCtoResistance(uint16_t adc_val)
{
    // ADC → Vout
    float v_out = (adc_val / ADC_MAX_VALUE) * ADC_VREF;
    if (v_out <= 0.0f) return INFINITY;
    // Bölücü denkleminden Rntc
    return NTC_BALANCE_RESISTOR * (ADC_VREF / v_out - 1.0f);
}

float NTC_ConvertResistanceToTempC(float resistance)
{
    // Steinhart–Hart (Beta) formülü
    const float T0_K = NTC_REF_TEMPERATURE_C + 273.15f;
    float inv_T = 1.0f / T0_K
                + (1.0f / NTC_BETA_COEFFICIENT) * logf(resistance / NTC_REF_RESISTANCE);
    float tempK = 1.0f / inv_T;
    return tempK - 273.15f;
}

void NTC_Read_Temperatures(int *temps)      // DEĞİŞİKLİK: float * → int *
{
    uint16_t raw[NTC_COUNT];
    NTC_Read_All(raw);

    // İlk sensörün sıcaklığını hem diziye hem de min/max başlangıcına koy
    float first_R = NTC_ConvertADCtoResistance(raw[0]);
    float first_T = NTC_ConvertResistanceToTempC(first_R);
    int first_T_int = (int)roundf(first_T); // DEĞİŞİKLİK: roundf + cast to int
    temps[0] = first_T_int;
    ntc_min_temperature = first_T_int;      // DEĞİŞİKLİK: int atama
    ntc_max_temperature = first_T_int;      // DEĞİŞİKLİK: int atama

    // Kalan sensörler
    for (size_t i = 1; i < NTC_COUNT; i++)
    {
        float R = NTC_ConvertADCtoResistance(raw[i]);
        float T = NTC_ConvertResistanceToTempC(R);
        int T_int = (int)roundf(T);         // DEĞİŞİKLİK: roundf + cast to int
        temps[i] = T_int;

        if (T_int < ntc_min_temperature) ntc_min_temperature = T_int;  // DEĞİŞİKLİK: int karşılaştırma
        if (T_int > ntc_max_temperature) ntc_max_temperature = T_int;  // DEĞİŞİKLİK: int karşılaştırma
    }
}

int NTC_GetMinTemperature(void)             // DEĞİŞİKLİK: float → int, roundf kaldırıldı (zaten int)
{
    return ntc_min_temperature;
}

int NTC_GetMaxTemperature(void)             // DEĞİŞİKLİK: float → int, roundf kaldırıldı (zaten int)
{
    return ntc_max_temperature;
}
