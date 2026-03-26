/*
 * comm_protocol.h
 *
 *  Created on: Aug 18, 2025
 *      Author: pxi1085
 */

#ifndef COMM_PROTOCOL_H
#define COMM_PROTOCOL_H
#include <stdint.h>

#define START_BYTE  0xAA
#define END_BYTE    0x55
#define MAX_MSG_LEN 64
#define TIMEOUT_TICKS 100  // 100ms zaman aşımı süresi
#define UART_TX_TIMEOUT 10


void comm_protocol_process_byte(uint8_t byte);
uint8_t calculate_crc8_atm(const uint8_t *data, uint8_t len);
void comm_protocol_process_message(uint8_t *msg, uint8_t len);



// main loop'tan çağrılacak: tamamlanmış mesaj var mı?
uint8_t comm_protocol_message_ready(void);

// main loop'tan çağrılacak: hazır mesajı işle
void comm_protocol_process_pending(void);



#endif
