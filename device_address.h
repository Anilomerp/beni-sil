/*
 * device_address.h
 *
 *  Created on: Aug 28, 2025
 *      Author: HASAN DURNA
 */

#ifndef DEVICE_ADDRESS_H
#define DEVICE_ADDRESS_H

#include "stm32h7xx_hal.h"


#define PIN_0_PORT GPIOE
#define PIN_0_PIN  GPIO_PIN_11 // MSB (2. bit)
#define PIN_1_PORT GPIOD
#define PIN_1_PIN  GPIO_PIN_14 // 1. bit
#define PIN_2_PORT GPIOB
#define PIN_2_PIN  GPIO_PIN_12 // LSB (0. bit)


void DeviceAddress_Init(void);
uint8_t DeviceAddress_Read(void);

#endif /* DEVICE_ADDRESS_H */
