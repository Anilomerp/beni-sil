/*
 * hi8435.h
 *
 *  Created on: Sep 19, 2025
 *      Author: HASAN DURNA
 */
#ifndef HI8435_H
#define HI8435_H

#include "stm32h7xx_hal.h"
#include <stdint.h>

// SPI çevresi ve pin tanımlamaları
#define HI8435_SPI         hspi3
#define HI8435_CS_GPIO     GPIOB
#define HI8435_CS_PIN      GPIO_PIN_3
#define HI8435_RESET_GPIO  GPIOA
#define HI8435_RESET_PIN   GPIO_PIN_8

#define HI8435_SPI_TIMEOUT   10  // Maksimum SPI bekleme süresi (ms)

// Komutlar
#define HI8435_CMD_READ_INPUTS  0xF8			// Read all input sense values
#define HI8435_CMD_WRITE_CFG    0x3A			// Write configuration register

// 0x04: WRITE PSEN<3:0> register (set GND/Open mode)


#ifdef __cplusplus
extern "C" {
#endif

void     HI8435_InitGNDOpen(void);
HAL_StatusTypeDef HI8435_ReadAll(void);
uint8_t  HI8435_GetPin(uint8_t index);      // Belirli SO pin durumu
void     HI8435_GetAll(uint8_t *buffer32);  // Tüm 32 pini tek seferde al

// Global buffer: en son okunan 32 kanal değerleri
extern uint8_t HI8435_sense_states[32];

#ifdef __cplusplus
}
#endif

#endif // HI8435_H

