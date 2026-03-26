///*
// * hi8429.h
// *
// *  Created on: Sep 19, 2025
// *      Author: HASAN DURNA
// */
//
//#ifndef __HI8429_H__
//#define __HI8429_H__
//
//#include <stdint.h>
//#include "stm32h7xx_hal.h" // SPI handle için gerekli
//
//#define HI8429_NUM_CHANNELS 8
//#define HI8429_TIMEOUT        10  // ms
//
//// === GPIO Pin Definitions ===
//#define HI8429_CS_GPIO_Port    GPIOE
//#define HI8429_CS_Pin          GPIO_PIN_3
//
//#define HI8429_SEL_GPIO_Port   GPIOA
//#define HI8429_SEL0_Pin        GPIO_PIN_3
//#define HI8429_SEL1_Pin        GPIO_PIN_2
//
//#define HI8429_MR_GPIO_Port    GPIOE
//#define HI8429_MR_Pin          GPIO_PIN_4
//
//#define HI8429_DNBC_GPIO_Port  GPIOC			// şu an için DNBC kullanmıyoruz
//#define HI8429_DNBC_Pin		   GPIO_PIN_12
//
//// === API ===
//#ifdef __cplusplus
//extern "C" {
//#endif
//
//void HI8429_HardwareReset(void);
//void HI8429_Init_GND_Open_Mode(void);
//void HI8429_Set_Thresholds(uint8_t glo_code, uint8_t ghi_code);
//void HI8429_Read_States(void);
//uint8_t HI8429_GetPin(uint8_t index);
//
//extern uint8_t HI8429_sense_states[8];
//
//#ifdef __cplusplus
//}
//#endif
//
//#endif // __HI8429_H__

















/*
 * hi8429.h
 *
 *  Created on: Sep 19, 2025
 *      Author: HASAN DURNA
 */

#ifndef __HI8429_H__
#define __HI8429_H__

#include <stdint.h>
#include "stm32h7xx_hal.h" // SPI handle için gerekli

#define HI8429_NUM_CHANNELS 8
#define HI8429_TIMEOUT        10  // ms

// === GPIO Pin Definitions ===
#define HI8429_CS_GPIO_Port    GPIOE
#define HI8429_CS_Pin          GPIO_PIN_3

#define HI8429_SEL_GPIO_Port   GPIOA
#define HI8429_SEL0_Pin        GPIO_PIN_3
#define HI8429_SEL1_Pin        GPIO_PIN_2

#define HI8429_MR_GPIO_Port    GPIOE
#define HI8429_MR_Pin          GPIO_PIN_4

#define HI8429_DNBC_GPIO_Port  GPIOC			// şu an için DNBC kullanmıyoruz
#define HI8429_DNBC_Pin		   GPIO_PIN_12

// === API ===
#ifdef __cplusplus
extern "C" {
#endif

void HI8429_HardwareReset(void);
void HI8429_Init_GND_Open_Mode(void);
// void HI8429_Set_Thresholds(uint8_t glo_code, uint8_t ghi_code);
void HI8429_Set_Thresholds(uint8_t glo_code, uint8_t ghi_code);
//void HI8429_Read_States(void);
HAL_StatusTypeDef HI8429_Read_States(void);
uint8_t HI8429_GetPin(uint8_t index);

extern uint8_t HI8429_sense_states[8];

#ifdef __cplusplus
}
#endif

#endif // __HI8429_H__











