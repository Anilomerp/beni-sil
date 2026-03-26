/*
 * device_address.c
 *
 *  Created on: Aug 28, 2025
 *      Author: HASAN DURNA
 */

#include "device_address.h"

void DeviceAddress_Init(void)
{

}

uint8_t DeviceAddress_Read(void)
{
    uint8_t bit0 = HAL_GPIO_ReadPin(PIN_0_PORT, PIN_0_PIN); // PE11
    uint8_t bit1 = HAL_GPIO_ReadPin(PIN_1_PORT, PIN_1_PIN); // PD14
    uint8_t bit2 = HAL_GPIO_ReadPin(PIN_2_PORT, PIN_2_PIN); // PB12

    uint8_t address = (bit0 << 2) | (bit1 << 1) | bit2; // PE11: 2. bit, PD14: 1. bit, PB12: 0. bit
    return address;
}
