/*
 * pwm_driver.c
 *
 *  Created on: Sep 19, 2025
 *      Author: HASAN DURNA
 */

#include "pwm_driver.h"
#include "stm32h7xx_hal.h"
#include <math.h>   // isnan
#include <stddef.h>
#include "stm32h7xx_hal_tim.h"

static bool manual_mode = false;
static uint8_t manual_fan_level = 4;


/* Low-level PWM driver implementation */

extern TIM_HandleTypeDef htim3;

static uint32_t PercentToPulse(float percent) {
    if (percent < 0.0f)   percent = 0.0f;
    if (percent > 100.0f) percent = 100.0f;

    float inverted = 100.0f - percent;  								// PWM sinyali ters fazlı fan gelince bunu kontrol et
    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim3);
    return (uint32_t)((inverted / 100.0f) * arr);

//    uint32_t arr = htim3.Init.Period;
//    return (uint32_t)((percent / 100.0f) * arr);
}

void PWM_Init(void) {
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
}

void PWM_SetDuty(PWM_Channel_t ch, float percent) {
    uint32_t pulse = PercentToPulse(percent);
    __HAL_TIM_SET_COMPARE(&htim3, ch, pulse);
//    __HAL_TIM_GENERATE_EVENT(&htim8, TIM_EVENTSOURCE_UPDATE);
    htim3.Instance->EGR = TIM_EGR_UG;	// Immediate update
}

void PWM_SetAllDutySync(float percent) {
    uint32_t pulse = PercentToPulse(percent);
    htim3.Instance->CCR2 = pulse;
    htim3.Instance->CCR3 = pulse;
    htim3.Instance->CCR4 = pulse;
//    __HAL_TIM_GENERATE_EVENT(&htim8, TIM_EVENTSOURCE_UPDATE);
    htim3.Instance->EGR = TIM_EGR_UG;	// Update event to sync all
}


/* Fan control implementation */

#define FAN_SPEED_0     0
#define FAN_SPEED_1    25
#define FAN_SPEED_2    50
#define FAN_SPEED_3    75
#define FAN_SPEED_4   100

float TEMP_THRESHOLD_2 =  30.0f;
float TEMP_THRESHOLD_3 =  35.0f;
float TEMP_THRESHOLD_4 =  40.0f;

#define TEMP_MIN_VALID    -20.0f
#define TEMP_MAX_VALID     80.0f




// Sıcaklığa bağlı hız hesaplama (%)

static uint8_t compute_auto_duty(float temp) {
    if (temp > TEMP_THRESHOLD_4) return FAN_SPEED_4;
    else if (temp > TEMP_THRESHOLD_3) return FAN_SPEED_3;
    else if (temp > TEMP_THRESHOLD_2) return FAN_SPEED_2;
    else return FAN_SPEED_1;
}

void FanControl_Init(void) {
    PWM_Init();
    manual_mode = false;
    PWM_SetAllDutySync((float)FAN_SPEED_1);		// Başlangıçta %25 hız
}

bool FanControl_IsManualMode(void)
{
    return manual_mode;
}


void FanControl_SetManualMode(bool enable) {
    manual_mode = enable;
}

void FanControl_SetManualLevel(uint8_t level) {
    if (level <= 4) {
        manual_fan_level = level;
    }
}

bool FanControl_GetManualMode(void)
{
    return manual_mode;
}


void FanControl_Update(float ntc_max_temperature) {
    uint8_t duty;
    // Güvenlik kontrolü — sıcaklık değeri geçersizse fanı %100'e al
    if (isnan(ntc_max_temperature) ||
        ntc_max_temperature < TEMP_MIN_VALID ||
        ntc_max_temperature > TEMP_MAX_VALID) {
        duty = FAN_SPEED_4;
    }
    else if (manual_mode) {
        switch (manual_fan_level) {
            case 0: duty = FAN_SPEED_0; break;
            case 1: duty = FAN_SPEED_1; break;
            case 2: duty = FAN_SPEED_2; break;
            case 3: duty = FAN_SPEED_3; break;
            case 4: duty = FAN_SPEED_4; break;
            default: duty = FAN_SPEED_4; break;
        }
    }

    // Otomatik mod — sıcaklığa göre kademe
    else {
        duty = compute_auto_duty(ntc_max_temperature);
    }
    PWM_SetAllDutySync((float)duty);
}

uint8_t FanControl_GetManualSpeedPercent(void)			// FAN kademesini OLED ekranda görmek için gerekli
{
    switch (manual_fan_level) {
        case 0: return FAN_SPEED_0;
        case 1: return FAN_SPEED_1;
        case 2: return FAN_SPEED_2;
        case 3: return FAN_SPEED_3;
        case 4: return FAN_SPEED_4;
        default: return 0;
    }
}
