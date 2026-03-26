/*
 * pwm_driver.h
 *
 *  Created on: Sep 19, 2025
 *      Author: HASAN DURNA
 */

#ifndef PWM_DRIVER_H
#define PWM_DRIVER_H

#include "stm32h7xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    PWM_CH2 = TIM_CHANNEL_2,
    PWM_CH3 = TIM_CHANNEL_3,
    PWM_CH4 = TIM_CHANNEL_4
} PWM_Channel_t;

extern float TEMP_THRESHOLD_2;
extern float TEMP_THRESHOLD_3;
extern float TEMP_THRESHOLD_4;

void PWM_Init(void);
void FanControl_Init(void);
bool FanControl_IsManualMode(void);
bool FanControl_GetManualMode(void);
void PWM_SetAllDutySync(float percent);
void FanControl_SetManualMode(bool enable);
void FanControl_SetManualLevel(uint8_t level);
uint8_t FanControl_GetManualSpeedPercent(void);
void PWM_SetDuty(PWM_Channel_t ch, float percent);
void FanControl_Update(float ntc_max_temperature);

#endif // PWM_DRIVER_H
