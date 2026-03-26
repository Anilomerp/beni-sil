/*
 * relay_manager.h
 *
 *  Created on: Aug 18, 2025
 *      Author: HASAN DURNA
 */

#ifndef RELAY_MANAGER_H
#define RELAY_MANAGER_H

#define RELAY_COUNT 40
#define UART_TX_TIMEOUT 10

#include <stdint.h>
#include "stm32h7xx_hal.h"
#include <stdbool.h>

extern uint8_t HOLT_sensor_states[40];
extern uint8_t relay_states[RELAY_COUNT];



typedef void (*RelayInitFeedbackCallback)(const char *message);

void relay_manager_init(void);
void relay_manager_handle_command(uint8_t *data, uint8_t len);
void relay_manager_force_all_off(void);
void relay_manager_send_status(uint8_t relay_id);
bool update_HOLT_sensor_states(void);
// void update_HOLT_sensor_states(void);
void send_feedback(uint8_t cmd, uint8_t subcmd, uint8_t status);
void relay_manager_process_command_with_check(uint8_t cmd, uint8_t subcmd, uint8_t arg, uint8_t addr);

uint8_t relay_manager_get_relay_state(uint8_t relay_id);
uint8_t* relay_manager_get_all_states(void);



// Ana komutlar (Command IDs)
#define CMD_RELAY_CONTROL       0x10  // Röle kontrol komutu
#define CMD_FAN_CONTROL         0x20  // Fan kontrol komutu
#define CMD_TEMPERATURE         0x30  // Sıcaklık komutu
#define CMD_DEVICE_ADDRESS      0x40  // Cihaz adresi komutu
#define CMD_SYSTEM_STATUS       0x50  // Sistem geri bildirimleri (timeout, buffer full vs.)
#define CMD_OLED_CONTROL        0x60  // OLED ekran komutu
#define CMD_THRESHOLD_CHANCE	0x70  // Fanın %100 hıza çıkacagı yeni eşik değerini belirle

// Röle için alt komutlar
#define SUBCMD_RELAY_ON         0x01  // Röle aç
#define SUBCMD_RELAY_OFF        0x02  // Röle kapa
#define SUBCMD_RELAY_READ       0x03  // Röle durumu oku


// Fan için alt komutlar
#define SUBCMD_FAN_MANUAL       0x01  // Manuel mod
#define SUBCMD_FAN_AUTO         0x05  // Otomatik mod

// Sıcaklık için alt komutlar
#define SUBCMD_TEMP_ALL         0x00  // Tüm sıcaklıkları oku
#define SUBCMD_TEMP_MAX         0x01  // Maksimum sıcaklık
#define SUBCMD_TEMP_MIN         0x02  // Minimum sıcaklık
#define SUBCMD_TEMP_ONE         0x03  // Belirli sensör

// OLED ekran için alt komutlar
#define SUBCMD_OLED_OFF         0x00  // Ekranı kapat
#define SUBCMD_OLED_ON          0x01  // Ekranı aç

// Başarı durum kodları
#define STATUS_OK               0x00  // İşlem başarılı
#define STATUS_HOLT_NOT_PRESENT 0xE0  //  STATUS_HOLT_NOT_PRESENT
#define STATUS_ERROR            0xEE  // Genel hata
#define STATUS_TIMEOUT          0xE1  // Timeout
#define STATUS_BUFFER_FULL      0xE2  // Buffer dolu
#define STATUS_INVALID_LENGTH   0xE3  // Geçersiz uzunluk
#define STATUS_MISSING_SUBCMD   0xE4  // Alt komut eksik
#define STATUS_UNKNOWN_SUBCMD   0xE5  // Tanımsız alt komut
#define STATUS_RELAY_NOT_RESET  0xE6  // Röleler sıfırlanamadı (HOLT feedback eşleşmedi)
#define STATUS_CRC_ERROR 		0xE7  // Yanlış CRC
#define STATUS_IWDG_ERROR		0XE8  // Watchdog timer sistemi resetledi



// Fan özel durum kodları
#define STATUS_FAN_MANUAL_OK   		 0xF1  // Fan manuel ok
#define STATUS_FAN_AUTO_OK    		 0xF2  // Fan auto ok
#define STATUS_FAN_UNKNOWN_SUBCMD    0xF3  // Tanımsız fan alt komutu
#define STATUS_FAN_MISSING_SUBCMD    0xF4  // Alt komut eksik (fan)
#define STATUS_MISSING_ARGUMENT      0xFC  // Alt komut eksik (threshold)
#define STATUS_ARGUMENT_OUT_OF_RANGE 0xFD  // Makul değer aralığı dışı

// Sıcaklık özel durum kodları
#define STATUS_TEMP_ALL_OK           0xF5  // Tüm sıcaklıklar başarıyla okundu
#define STATUS_TEMP_MAX_OK           0xF6  // Maks sıcaklık başarıyla okundu
#define STATUS_TEMP_MIN_OK           0xF7  // Min sıcaklık başarıyla okundu
#define STATUS_TEMP_MISSING_SUBCMD   0xF8  // Alt komut eksik (sıcaklık)
#define STATUS_TEMP_UNKNOWN_SUBCMD   0xF9  // Tanımsız sıcaklık alt komutu
#define STATUS_TEMP_MISSING_INDEX    0xFA  // Belirli sensör istenmiş ama index yok
#define STATUS_TEMP_UNKNOWN_INDEX    0xFB  // Belirtilen sensör index geçersiz


//SPI hata kodları
#define STATUS_SPI_ERROR			 0xBB	// SPI hatası





#endif // RELAY_MANAGER_H



