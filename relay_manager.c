///*
// * relay_manager.c
// *
// *  Created on: Sep 19, 2025
// *      Author: HASAN DURNA
// */
//
//#include "main.h"
//#include "hi8435.h"
//#include "hi8429.h"
//#include "relay_manager.h"
//#include "comm_protocol.h"
//
//
//#define RELAY_COUNT 40
//
//extern UART_HandleTypeDef huart8;
//extern uint8_t device_address;
//
//uint8_t HOLT_sensor_states[40] = {0};
//uint8_t relay_states[RELAY_COUNT] = {0};
//
//typedef struct {
//    GPIO_TypeDef *port;
//    uint16_t pin;
//} relay_gpio_t;
//
//static const relay_gpio_t relays[RELAY_COUNT] = {
//    {GPIOB, GPIO_PIN_5},   // 0
//    {GPIOG, GPIO_PIN_6},   // 1
//    {GPIOB, GPIO_PIN_6},   // 2
//    {GPIOG, GPIO_PIN_7},   // 3
//    {GPIOB, GPIO_PIN_9},   // 4
//    {GPIOG, GPIO_PIN_8},   // 5
//    {GPIOE, GPIO_PIN_15},  // 6
//    {GPIOG, GPIO_PIN_9},   // 7
//    {GPIOD, GPIO_PIN_11},  // 8
//    {GPIOG, GPIO_PIN_10},  // 9
//    {GPIOC, GPIO_PIN_13},  // 10
//    {GPIOG, GPIO_PIN_11},  // 11
//    {GPIOC, GPIO_PIN_14},  // 12
//    {GPIOG, GPIO_PIN_12},  // 13
//    {GPIOC, GPIO_PIN_15},  // 14
//    {GPIOG, GPIO_PIN_13},  // 15
//    {GPIOD, GPIO_PIN_0},   // 16
//    {GPIOG, GPIO_PIN_14},  // 17
//    {GPIOD, GPIO_PIN_1},  // 18
//    {GPIOD, GPIO_PIN_13},  // 19
//    {GPIOD, GPIO_PIN_15},  // 20
//    {GPIOE, GPIO_PIN_7},   // 21
//    {GPIOD, GPIO_PIN_3},   // 22
//    {GPIOE, GPIO_PIN_8},   // 23
//    {GPIOD, GPIO_PIN_4},   // 24
//    {GPIOE, GPIO_PIN_9},   // 25
//    {GPIOD, GPIO_PIN_5},   // 26
//    {GPIOE, GPIO_PIN_10},  // 27
//    {GPIOB, GPIO_PIN_10},  // 28
//    {GPIOE, GPIO_PIN_12},  // 29
//    {GPIOD, GPIO_PIN_7},   // 30
//    {GPIOE, GPIO_PIN_13},  // 31
//    {GPIOD, GPIO_PIN_8},   // 32
//    {GPIOE, GPIO_PIN_14},  // 33
//    {GPIOD, GPIO_PIN_9},   // 34
//    {GPIOB, GPIO_PIN_11},  // 35
//    {GPIOD, GPIO_PIN_10},  // 36
//    {GPIOF, GPIO_PIN_14},  // 37
//    {GPIOD, GPIO_PIN_12},  // 38
//    {GPIOF, GPIO_PIN_15}   // 39
//};
//
//
//bool update_HOLT_sensor_states(void)
//{
//    HAL_StatusTypeDef st1 = HI8435_ReadAll();
//    HAL_StatusTypeDef st2 = HI8429_Read_States();
//
//    if (st1 != HAL_OK || st2 != HAL_OK) {
//        return false; // sensör yok / SPI hata / timeout
//    }
//
//    for (uint8_t i = 0; i < 32; i++) {
//        HOLT_sensor_states[i] = HI8435_sense_states[i];
//    }
//    for (uint8_t i = 0; i < 8; i++) {
//        HOLT_sensor_states[32 + i] = HI8429_sense_states[i];
//    }
//
//    return true;
//}
//
//void relay_manager_init(void) {
//    relay_manager_force_all_off();
//
//   // void HI8435_InitGNDOpen();
//
//
//    bool holt_ok = update_HOLT_sensor_states();
//
//        if (!holt_ok) {
//            send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_HOLT_NOT_PRESENT);
//            // Sensör yoksa HOLT_sensor_states zaten sıfır → devam et
//        }
//        else {
//            int all_ok = 1;
//            for (int i = 0; i < RELAY_COUNT; i++) {
//                if (HOLT_sensor_states[i] != 0) {
//                    all_ok = 0;
//                    break;
//                }
//            }
//
//            if (all_ok) {
//                send_feedback(CMD_SYSTEM_STATUS, STATUS_OK, 0x00);
//            } else {
//                send_feedback(CMD_SYSTEM_STATUS, STATUS_RELAY_NOT_RESET, 0x00);
//            }
//        }
//
//
//
//
//
//
//
//    int all_ok = 1;
//    for (int i = 0; i < RELAY_COUNT; i++) {
//        if (HOLT_sensor_states[i] != 0) {
//            all_ok = 0;
//            break;
//        }
//    }
//
//    if (all_ok) {
//        send_feedback(CMD_SYSTEM_STATUS, STATUS_OK, 0x00);
//    } else {
//        send_feedback(CMD_SYSTEM_STATUS, STATUS_RELAY_NOT_RESET, 0x00);
//    }
//}
//
//
//void relay_manager_send_status(uint8_t relay_id) {
//    if (relay_id >= RELAY_COUNT) return;
//
//
//
//    uint8_t response[8] = {
//        0xAA, device_address, 0x10, 0x02, relay_id + 1,
//		HOLT_sensor_states[relay_id], 0x00, 0x55
//    };
//
//    // CRC hesapla: addr, cmd, len, subcmd, status
//    response[6] = calculate_crc8_atm(&response[1], 5);
//
//    HAL_UART_Transmit(&huart8, response, sizeof(response), UART_TX_TIMEOUT);
//}
//
//
//void relay_manager_handle_command(uint8_t *data, uint8_t len) {
//    for (int i = 0; i < len; i += 2) {
//        uint8_t relay_id = data[i];
//        uint8_t state = data[i + 1];
//        if (relay_id >= RELAY_COUNT) continue;
//
//        const relay_gpio_t *target = &relays[relay_id];
//
//        // Çift indeksli röle açılırsa, diğer çiftleri kapat
//        if ((relay_id % 2 == 0) && state) {
//            for (int j = 0; j < RELAY_COUNT; j += 2) {
//                if (j == relay_id) continue;
//                HAL_GPIO_WritePin(relays[j].port, relays[j].pin, GPIO_PIN_RESET);
//                relay_states[j] = 0;
//            }
//        }
//
//        HAL_GPIO_WritePin(target->port, target->pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
//        relay_states[relay_id] = state ? 1 : 0;
//    }
//}
//
//void relay_manager_force_all_off(void)
//{
//    for (int i = 0; i < RELAY_COUNT; i++) {
//        HAL_GPIO_WritePin(relays[i].port, relays[i].pin, GPIO_PIN_RESET);
//        relay_states[i] = 0;
//    }
//}
//
//uint8_t relay_manager_get_relay_state(uint8_t relay_id) {
//    if (relay_id >= RELAY_COUNT) return 0xFF;
//    return relay_states[relay_id];
//}
//
//uint8_t* relay_manager_get_all_states(void) {
//    return relay_states;
//}
//
//// Yeni eklenen komut işlemesi
//void relay_manager_process_command_with_check(uint8_t cmd, uint8_t subcmd, uint8_t arg, uint8_t addr)
//{
//    (void)cmd;
//
//    if (arg == 0 || arg > RELAY_COUNT) {
//        uint8_t resp[8] = {0xAA, addr, 0x10, 0x02, 0xE9, arg, 0x00, 0x55};
//        resp[6] = calculate_crc8_atm(&resp[1], 5);
//        HAL_UART_Transmit(&huart8, resp, 8, UART_TX_TIMEOUT);
//        return;
//    }
//
//    uint8_t relay_index = arg - 1;
//    uint8_t cmd_data[] = { relay_index, (subcmd == 0x01) ? 0x01 : 0x00 };
//
//    relay_manager_handle_command(cmd_data, 2);
//
//    HAL_Delay(5); // röle + sense otursun
//
//    bool holt_ok = update_HOLT_sensor_states();
//
//    uint8_t ok_resp[8]    = { 0xAA, addr, 0x10, 0x02, subcmd, arg, 0x00, 0x55 };
//    uint8_t ee_resp[8]    = { 0xAA, addr, 0x10, 0x02, 0xEE,  arg, 0x00, 0x55 };
//    uint8_t e0_resp[8]    = { 0xAA, addr, 0x10, 0x02, STATUS_HOLT_NOT_PRESENT, arg, 0x00, 0x55 };
//
//    ok_resp[6] = calculate_crc8_atm(&ok_resp[1], 5);
//    ee_resp[6] = calculate_crc8_atm(&ee_resp[1], 5);
//    e0_resp[6] = calculate_crc8_atm(&e0_resp[1], 5);
//
//    // Sensör yoksa: 0xE0 dön
//    if (!holt_ok) {
//        HAL_UART_Transmit(&huart8, e0_resp, 8, UART_TX_TIMEOUT);
//        return;
//    }
//
//    // Sensör varsa: kıyas
//    if (relay_states[relay_index] == HOLT_sensor_states[relay_index]) {
//        HAL_UART_Transmit(&huart8, ok_resp, 8, UART_TX_TIMEOUT);
//    } else {
//        HAL_UART_Transmit(&huart8, ee_resp, 8, UART_TX_TIMEOUT);
//    }
//}
//
//
//void send_feedback(uint8_t cmd, uint8_t subcmd, uint8_t status)
//{
//	uint8_t response[8] = {
//	    0xAA,
//	    device_address,
//	    cmd,
//	    0x02,
//	    subcmd,
//	    status,
//	    0x00, // CRC buraya yazılacak
//	    0x55
//	};
//
//	// CRC hesaplanıyor: addr, cmd, len, subcmd, status alanlarına göre
//	response[6] = calculate_crc8_atm(&response[1], 5);
//
//	HAL_UART_Transmit(&huart8, response, sizeof(response), UART_TX_TIMEOUT);
//
//}



/*
 * relay_manager.c
 *
 *  Created on: Sep 19, 2025
 *      Author: HASAN DURNA
 */

#include "main.h"
#include "hi8435.h"
#include "hi8429.h"
#include "relay_manager.h"
#include "comm_protocol.h"
#include <stdbool.h>


#define RELAY_COUNT 40

extern UART_HandleTypeDef huart8;
extern uint8_t device_address;

uint8_t HOLT_sensor_states[40] = {0};
uint8_t relay_states[RELAY_COUNT] = {0};

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} relay_gpio_t;

static const relay_gpio_t relays[RELAY_COUNT] = {
    {GPIOB, GPIO_PIN_5},   // 0
    {GPIOG, GPIO_PIN_6},   // 1
    {GPIOB, GPIO_PIN_6},   // 2
    {GPIOG, GPIO_PIN_7},   // 3
    {GPIOB, GPIO_PIN_9},   // 4
    {GPIOG, GPIO_PIN_8},   // 5
    {GPIOE, GPIO_PIN_15},  // 6
    {GPIOG, GPIO_PIN_9},   // 7
    {GPIOD, GPIO_PIN_11},  // 8
    {GPIOG, GPIO_PIN_10},  // 9
    {GPIOC, GPIO_PIN_13},  // 10
    {GPIOG, GPIO_PIN_11},  // 11
    {GPIOC, GPIO_PIN_14},  // 12
    {GPIOG, GPIO_PIN_12},  // 13
    {GPIOC, GPIO_PIN_15},  // 14
    {GPIOG, GPIO_PIN_13},  // 15
    {GPIOD, GPIO_PIN_0},   // 16
    {GPIOG, GPIO_PIN_14},  // 17
    {GPIOD, GPIO_PIN_1},   // 18
    {GPIOD, GPIO_PIN_13},  // 19
    {GPIOD, GPIO_PIN_15},  // 20
    {GPIOE, GPIO_PIN_7},   // 21
    {GPIOD, GPIO_PIN_3},   // 22
    {GPIOE, GPIO_PIN_8},   // 23
    {GPIOD, GPIO_PIN_4},   // 24
    {GPIOE, GPIO_PIN_9},   // 25
    {GPIOD, GPIO_PIN_5},   // 26
    {GPIOE, GPIO_PIN_10},  // 27
    {GPIOB, GPIO_PIN_10},  // 28
    {GPIOE, GPIO_PIN_12},  // 29
    {GPIOD, GPIO_PIN_7},   // 30
    {GPIOE, GPIO_PIN_13},  // 31
    {GPIOD, GPIO_PIN_8},   // 32
    {GPIOE, GPIO_PIN_14},  // 33
    {GPIOD, GPIO_PIN_9},   // 34
    {GPIOB, GPIO_PIN_11},  // 35
    {GPIOD, GPIO_PIN_10},  // 36
    {GPIOF, GPIO_PIN_14},  // 37
    {GPIOD, GPIO_PIN_12},  // 38
    {GPIOF, GPIO_PIN_15}   // 39
};

//void update_HOLT_sensor_states(void) {
//
//	HI8435_ReadAll();
//	HI8429_Read_States();
//
//    for (uint8_t i = 0; i < 32; i++) {
//        HOLT_sensor_states[i] = HI8435_sense_states[i];
//    }
//    for (uint8_t i = 0; i < 8; i++) {
//        HOLT_sensor_states[32 + i] = HI8429_sense_states[i];
//    }
//}

bool update_HOLT_sensor_states(void)
{
    HAL_StatusTypeDef st1 = HI8435_ReadAll();
    HAL_StatusTypeDef st2 = HI8429_Read_States();

    if (st1 != HAL_OK || st2 != HAL_OK) {
        return false; // sensör yok / SPI hata / timeout
    }

    for (uint8_t i = 0; i < 32; i++) {
        HOLT_sensor_states[i] = HI8435_sense_states[i];
    }
    for (uint8_t i = 0; i < 8; i++) {
        HOLT_sensor_states[32 + i] = HI8429_sense_states[i];
    }

    return true;
}

void relay_manager_init(void) {
    relay_manager_force_all_off();        // GPIO pinlerini sıfırla
    HI8435_InitGNDOpen();
    update_HOLT_sensor_states();          // Gerçek röle durumlarını oku

    int all_ok = 1;
    for (int i = 0; i < RELAY_COUNT; i++) {
        if (HOLT_sensor_states[i] != 0) {
            all_ok = 0;
            break;
        }
    }

    if (all_ok) {
        send_feedback(CMD_SYSTEM_STATUS, STATUS_OK, 0x00);
    } else {
        send_feedback(CMD_SYSTEM_STATUS, STATUS_RELAY_NOT_RESET, 0x00);
    }
}


void relay_manager_send_status(uint8_t relay_id) {
    if (relay_id >= RELAY_COUNT) return;

    // update_HOLT_sensor_states(); buna gerek var mı emin değilim ?

    uint8_t response[8] = {
        0xAA, device_address, 0x10, 0x02, relay_id + 1,
		HOLT_sensor_states[relay_id], 0x00, 0x55
    };

    // CRC hesapla: addr, cmd, len, subcmd, status
    response[6] = calculate_crc8_atm(&response[1], 5);

    HAL_UART_Transmit(&huart8, response, sizeof(response), UART_TX_TIMEOUT);
}


void relay_manager_handle_command(uint8_t *data, uint8_t len) {
    for (int i = 0; i < len; i += 2) {
        uint8_t relay_id = data[i];
        uint8_t state = data[i + 1];
        if (relay_id >= RELAY_COUNT) continue;

        const relay_gpio_t *target = &relays[relay_id];

        // Çift indeksli röle açılırsa, diğer çiftleri kapat
        if ((relay_id % 2 == 0) && state) {
            for (int j = 0; j < RELAY_COUNT; j += 2) {
                if (j == relay_id) continue;
                HAL_GPIO_WritePin(relays[j].port, relays[j].pin, GPIO_PIN_RESET);
                relay_states[j] = 0;
            }
        }

        HAL_GPIO_WritePin(target->port, target->pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
        relay_states[relay_id] = state ? 1 : 0;
    }
}

void relay_manager_force_all_off(void)
{
    for (int i = 0; i < RELAY_COUNT; i++) {
        HAL_GPIO_WritePin(relays[i].port, relays[i].pin, GPIO_PIN_RESET);
        relay_states[i] = 0;
    }
}

uint8_t relay_manager_get_relay_state(uint8_t relay_id) {
    if (relay_id >= RELAY_COUNT) return 0xFF;
    return relay_states[relay_id];
}

uint8_t* relay_manager_get_all_states(void) {
    return relay_states;
}



void relay_manager_process_command_with_check(uint8_t cmd, uint8_t subcmd, uint8_t arg, uint8_t addr)
{
    (void)cmd;

    if (arg == 0 || arg > RELAY_COUNT) {
        uint8_t resp[8] = {0xAA, addr, 0x10, 0x02, 0xE9, arg, 0x00, 0x55};
        resp[6] = calculate_crc8_atm(&resp[1], 5);
        HAL_UART_Transmit(&huart8, resp, 8, UART_TX_TIMEOUT);
        return;
    }

    uint8_t relay_index = arg - 1;
    uint8_t cmd_data[] = { relay_index, (subcmd == 0x01) ? 0x01 : 0x00 };

    relay_manager_handle_command(cmd_data, 2);

    HAL_Delay(50); // röle + sense otursun  bura 5 idi daha önce



    bool holt_ok = update_HOLT_sensor_states();


    uint8_t ok_resp[8]    = { 0xAA, addr, 0x10, 0x02, subcmd, arg, 0x00, 0x55 };
    uint8_t ee_resp[8]    = { 0xAA, addr, 0x10, 0x02, 0xEE,  arg, 0x00, 0x55 };
    uint8_t e0_resp[8]    = { 0xAA, addr, 0x10, 0x02, 0xE1, arg, 0x00, 0x55 };  	// STATUS_HOLT_NOT_PRESENT

    ok_resp[6] = calculate_crc8_atm(&ok_resp[1], 5);
    ee_resp[6] = calculate_crc8_atm(&ee_resp[1], 5);
    e0_resp[6] = calculate_crc8_atm(&e0_resp[1], 5);

    // Sensör yoksa: 0xE0 dön
    if (!holt_ok) {
        HAL_UART_Transmit(&huart8, e0_resp, 8, UART_TX_TIMEOUT);
        return;
    }

    // Sensör varsa: kıyas
//    if (relay_states[relay_index] == HOLT_sensor_states[relay_index]) {
//        HAL_UART_Transmit(&huart8, ok_resp, 8, UART_TX_TIMEOUT);
//    } else {
//        HAL_UART_Transmit(&huart8, ee_resp, 8, UART_TX_TIMEOUT);
//    }

    uint8_t expected_sensor;
    if (relay_index < 32) {
        // HI8435 — eski mantık
        expected_sensor = (relay_states[relay_index] == 1) ? 0 : 1;
    } else {
        // HI8429 — yeni mantık
        expected_sensor = (relay_states[relay_index] == 1) ? 1 : 0;
    }

        if (HOLT_sensor_states[relay_index] == expected_sensor) {
            HAL_UART_Transmit(&huart8, ok_resp, 8, UART_TX_TIMEOUT);
        } else {
            HAL_UART_Transmit(&huart8, ee_resp, 8, UART_TX_TIMEOUT);
        }

}




void send_feedback(uint8_t cmd, uint8_t subcmd, uint8_t status)
{
	uint8_t response[8] = {
	    0xAA,
	    device_address,
	    cmd,
	    0x02,
	    subcmd,
	    status,
	    0x00, // CRC buraya yazılacak
	    0x55
	};

	// CRC hesaplanıyor: addr, cmd, len, subcmd, status alanlarına göre
	response[6] = calculate_crc8_atm(&response[1], 5);

	HAL_UART_Transmit(&huart8, response, sizeof(response), UART_TX_TIMEOUT);

}

