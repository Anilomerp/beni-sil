/*
 * comm_protocol.c
 *
 *  Created on: Aug 18, 2025
 *      Author: HASAN DURNA
 */

#include "device_address.h"
#include "comm_protocol.h"
#include "relay_manager.h"
#include "oled_ssd1322.h"
#include "pwm_driver.h"
#include "ntc_reader.h"
#include "main.h"
#include "spi_bridge.h"
#include <stdio.h>
#include <string.h>



extern SPI_HandleTypeDef hspi2;
extern SPI_HandleTypeDef hspi3;
extern SPI_HandleTypeDef hspi4;


#define PENDING_MAX_LEN  64   // sende MAX_MSG_LEN kaçsa onu kullan

static volatile uint8_t  pending_ready = 0;
static volatile uint16_t pending_len   = 0;
static uint8_t            pending_buf[PENDING_MAX_LEN];





extern UART_HandleTypeDef huart8;
extern int temperatures[NTC_COUNT];
extern float max_temp;
extern float min_temp;
extern uint8_t device_address;

uint32_t last_byte_tick = 0;  // Son alınan byte'ın zaman damgası
uint8_t msg_buf[MAX_MSG_LEN];
uint8_t msg_index = 0;
uint8_t collecting = 0;


void comm_protocol_process_byte(uint8_t byte)
{
    // Mesaj toplama modunda değilsek ve gelen bayt başlangıç baytı değilse,
    // fonksiyonu hemen sonlandır. Bu, gereksiz işlemlerden kaçınır.
    if (!collecting && byte != START_BYTE) {
        return;
    }

    // Zaman aşımı (timeout) kontrolü:
    // Sadece bir mesaj toplama modundayken ve son bayt alış zamanı aşıldığında çalışır.
    if (collecting && (HAL_GetTick() - last_byte_tick > TIMEOUT_TICKS)) {
        collecting = 0;
        msg_index = 0;
        memset(msg_buf, 0, MAX_MSG_LEN);
   //     send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_TIMEOUT);
        return;
    }

    // Başlangıç baytı (START_BYTE) geldiğinde yeni mesajı başlat.
    if (byte == START_BYTE) {
        if (collecting) {
            // Mesaj ortasında 0xAA → buffer'a ekle, sıfırlama
            msg_buf[msg_index++] = byte;
            last_byte_tick = HAL_GetTick();
            return;
        }
        // collecting=0 iken → yeni mesaj başlat
        collecting = 1;
        msg_index = 0;
        msg_buf[msg_index++] = byte;
        last_byte_tick = HAL_GetTick();
        return;
    }

    // Mesaj toplama modundaysak, gelen baytı tampona (buffer) ekle.
    if (collecting) {
        if (msg_index < MAX_MSG_LEN) {
            msg_buf[msg_index++] = byte;
            last_byte_tick = HAL_GetTick();


            if (byte == END_BYTE) {
                // Sadece beklenen uzunluğa ulaştıysak bitir
                // datalen = msg_buf[3], beklenen toplam = datalen + 6
                if (msg_index >= 6) {
                    uint8_t expected_len = msg_buf[3] + 6;
                    if (msg_index == expected_len) {
                        // gerçekten bitti
                        if (pending_ready == 0) {
                            uint16_t copy_len = msg_index;
                            if (copy_len > PENDING_MAX_LEN) copy_len = PENDING_MAX_LEN;
                            memcpy(pending_buf, msg_buf, copy_len);
                            pending_len = copy_len;
                            pending_ready = 1;
                        }
                        collecting = 0;
                        msg_index = 0;
                        return;
                    }
                }
            }






        } else {
            // Tampon dolduğunda hata mesajı ver ve işlemi sıfırla.
            collecting = 0;
            msg_index = 0;
            memset(msg_buf, 0, MAX_MSG_LEN);
         //   send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_BUFFER_FULL);
        }
    }
}






uint8_t comm_protocol_message_ready(void)
{
    return (pending_ready != 0);
}

void comm_protocol_process_pending(void)
{
    if (!pending_ready) return;

    // race riskini azaltmak için: önce flag'i indir
    pending_ready = 0;

    // pending_len volatile; local kopya al
    uint16_t len = pending_len;
    if (len == 0 || len > PENDING_MAX_LEN) {
        return;
    }

    comm_protocol_process_message(pending_buf, len);
}








void comm_protocol_process_message(uint8_t *msg, uint8_t len)
{
    if (len < 6) return;
    if (msg[0] != START_BYTE || msg[len - 1] != END_BYTE) return;

    uint8_t addr    = msg[1];
    uint8_t cmd     = msg[2];
    uint8_t datalen = msg[3];
    uint8_t *data   = &msg[4];
    uint8_t received_crc = msg[len - 2];             // sondan bir önceki byte CRC
    uint8_t computed_crc = calculate_crc8_atm(&msg[1], len - 3); // AA ve 55 hariç

//    if (received_crc != computed_crc)
//    {
//        send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_CRC_ERROR);
//        return;
//    }

    if (addr != device_address) return;

    if (cmd != 0x70)  // SPI bridge CRC gerektirmiyor
    {
        uint8_t received_crc = msg[len - 2];
        uint8_t computed_crc = calculate_crc8_atm(&msg[1], len - 3);

        if (received_crc != computed_crc)
        {
            send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_CRC_ERROR);
            return;
        }
    }


    if (cmd != 0x70)
    {
        if ((datalen + 6) != len) {
            send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_INVALID_LENGTH);
            return;
        }
    }
    else
    {
        if ((datalen + 5) != len) {
            send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_INVALID_LENGTH);
            return;
        }
    }


//    if ((datalen + 6) != len) {
//    	send_feedback(CMD_SYSTEM_STATUS, 0x00, STATUS_INVALID_LENGTH);
//        return;
//    }

    if (cmd == 0x10) {

        if (datalen < 2) {
        	send_feedback(CMD_RELAY_CONTROL, 0x00, STATUS_MISSING_SUBCMD);
            return;
        }

        uint8_t subcmd = data[0];
        uint8_t arg = data[1];

        switch (subcmd) {
            case 0x01: // Röle Açma
            case 0x02: // Röle Kapama
            {
            	uint8_t subcmd = data[0];
            	uint8_t arg = data[1];


            	if (subcmd == 0x02 && arg == 0x00) {	// Tüm röleleri kapat
            	    relay_manager_force_all_off();
            	    send_feedback(CMD_RELAY_CONTROL, 0x02, 0x00);  // feedback: hepsi kapandı
            	    return;
            	}

                relay_manager_process_command_with_check(cmd, subcmd, arg, addr);
                break;
            }

            case 0x03: // Röle Durum Sorgulama
            {
                if (arg == 0 || arg > RELAY_COUNT) break;



                uint8_t relay_index = arg - 1;
                uint8_t state = HOLT_sensor_states[relay_index];
                uint8_t reply[8] = { START_BYTE, addr, cmd, 0x02, 0x03, state, 0x00, END_BYTE };
                reply[6] = calculate_crc8_atm(&reply[1], 5);
                HAL_UART_Transmit(&huart8, reply, sizeof(reply), UART_TX_TIMEOUT);
                break;
            }

		}
    }


    else if (cmd == 0x20) {  // FAN KOMUTU
        if (datalen < 1) {
            send_feedback(CMD_FAN_CONTROL, 0x00, STATUS_MISSING_SUBCMD);
            return;
        }

        uint8_t subcmd = data[0];

        if (subcmd <= 0x04) {
            // Manuel hız ayarı (0–4)
            FanControl_SetManualMode(true);
            FanControl_SetManualLevel(subcmd);
            FanControl_Update(0.0f);  // dummy sıcaklık
            send_feedback(CMD_FAN_CONTROL, subcmd, STATUS_FAN_MANUAL_OK);
        }
        else if (subcmd == 0x05) {
            // Otomatik moda geçiş
            FanControl_SetManualMode(false);
            send_feedback(CMD_FAN_CONTROL, subcmd, STATUS_FAN_AUTO_OK);
        }
        else if (subcmd == 0x06) {
            // Yeni sıcaklık eşiği ayarı
            if (datalen < 2) {
                send_feedback(CMD_FAN_CONTROL, subcmd, STATUS_MISSING_ARGUMENT);
                return;
            }

            uint8_t new_thresh = data[1];
            if (new_thresh < 15 || new_thresh > 80) {  // makul aralık kontrolü
                send_feedback(CMD_FAN_CONTROL, subcmd, STATUS_ARGUMENT_OUT_OF_RANGE);
                return;
            }

            // pwm_driver.c içindeki global değişkenler
            TEMP_THRESHOLD_4 = (float)new_thresh;
            TEMP_THRESHOLD_3 = TEMP_THRESHOLD_4 - 5.0f;
            TEMP_THRESHOLD_2 = TEMP_THRESHOLD_4 - 10.0f;

            send_feedback(CMD_FAN_CONTROL, subcmd, STATUS_OK);
        }
        else {
            send_feedback(CMD_FAN_CONTROL, subcmd, STATUS_FAN_UNKNOWN_SUBCMD);
        }
    }


    else if (cmd ==  0x30) {
        if (datalen < 1) {
            send_feedback(CMD_TEMPERATURE, 0x00, STATUS_TEMP_MISSING_SUBCMD);
            return;
        }

        uint8_t subcmd = data[0];

        if (subcmd == SUBCMD_TEMP_ALL) {
            for (uint8_t i = 0; i < NTC_COUNT; ++i) {
                send_feedback(CMD_TEMPERATURE, i, (uint8_t)temperatures[i]);
            }
        }

        else if (subcmd == SUBCMD_TEMP_MAX) {
            int maxVal = temperatures[0];
            uint8_t maxIndex = 0;
            for (uint8_t i = 1; i < NTC_COUNT; ++i) {
                if (temperatures[i] > maxVal) {
                    maxVal = temperatures[i];
                    maxIndex = i;
                }
            }
            send_feedback(CMD_TEMPERATURE, maxIndex, (uint8_t)maxVal);
        }

        else if (subcmd == SUBCMD_TEMP_MIN) {
            float minVal = temperatures[0];
            uint8_t minIndex = 0;
            for (uint8_t i = 1; i < NTC_COUNT; ++i) {
                if (temperatures[i] < minVal) {
                    minVal = temperatures[i];
                    minIndex = i;
                }
            }
            send_feedback(CMD_TEMPERATURE, minIndex, (uint8_t)minVal);
        }

        else if (subcmd == SUBCMD_TEMP_ONE) {
            if (datalen < 2) {
                send_feedback(CMD_TEMPERATURE, subcmd, STATUS_TEMP_MISSING_INDEX);
                return;
            }

            uint8_t sensorIndex = data[1];
            if (sensorIndex >= NTC_COUNT) {
                send_feedback(CMD_TEMPERATURE, subcmd, STATUS_TEMP_UNKNOWN_INDEX);
                return;
            }

            send_feedback(CMD_TEMPERATURE, sensorIndex, (uint8_t)temperatures[sensorIndex]);
        }

        else {
            send_feedback(CMD_SYSTEM_STATUS, cmd, STATUS_UNKNOWN_SUBCMD);
        }
    }

    else if (cmd == 0x60) {  // OLED ekran kontrolü
        if (datalen < 1) {
            send_feedback(0x60, 0x00, STATUS_MISSING_SUBCMD);
            return;
        }

        uint8_t subcmd = data[0];

        if (subcmd == SUBCMD_OLED_ON) {
            SSD1322_DisplayOnOff(true);
            send_feedback(0x60, SUBCMD_OLED_ON, STATUS_OK);
        }
        else if (subcmd == SUBCMD_OLED_OFF) {
            SSD1322_DisplayOnOff(false);
            send_feedback(0x60, SUBCMD_OLED_OFF, STATUS_OK);
        }
        else {
            send_feedback(0x60, subcmd, STATUS_UNKNOWN_SUBCMD);
        }
    }

    else if (cmd == 0x70)
    {
        if (datalen < 2) return;

        uint8_t subcmd = data[0];
        uint8_t tx_len = datalen - 1;

        if (tx_len == 0 || tx_len > 64) return;  // buffer overflow koruması

        uint8_t *tx = &data[1];
        uint8_t rx[64];
        memset(rx, 0, sizeof(rx));

        SPI_HandleTypeDef *spi = NULL;
        GPIO_TypeDef *cs_port = NULL;
        uint16_t cs_pin = 0;

        if (subcmd == 0x02) {
            spi = &hspi2;
            cs_port = GPIOB;
            cs_pin = GPIO_PIN_2;
        }
        else if (subcmd == 0x03) {
            spi = &hspi3;
            cs_port = GPIOB;
            cs_pin = GPIO_PIN_3;
        }
        else if (subcmd == 0x04) {
            spi = &hspi4;
            cs_port = GPIOE;
            cs_pin = GPIO_PIN_3;
        }
        else {
            return;
        }

        HAL_GPIO_WritePin(cs_port, cs_pin, GPIO_PIN_RESET);
        HAL_StatusTypeDef spi_status = HAL_SPI_TransmitReceive(spi, tx, rx, tx_len, 100);
        HAL_GPIO_WritePin(cs_port, cs_pin, GPIO_PIN_SET);

        if (spi_status != HAL_OK) return;  // SPI hatası — cevap gönderme

        uint8_t resp[69];  // 4 header + 64 data max + 1 END = 69
        resp[0] = 0xAA;
        resp[1] = addr;
        resp[2] = 0x70;
        resp[3] = tx_len;
        memcpy(&resp[4], rx, tx_len);
        resp[4 + tx_len] = 0x55;

        HAL_UART_Transmit(&huart8, resp, tx_len + 5, UART_TX_TIMEOUT);
    }

}

uint8_t calculate_crc8_atm(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0x00;
    for (uint8_t i = 0; i < len; ++i)
    {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; ++j)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
    return crc;
}
