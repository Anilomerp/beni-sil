/////*
//// * hi8435.c
//// *
//// *  Created on: Sep 19, 2025
//// *      Author: HASAN DURNA
//// */
////
////#include "hi8435.h"
////#include "main.h"
////
////extern SPI_HandleTypeDef HI8435_SPI;
////
////// Son okunan verilerin tutulduğu kullanıcı buffer
////// HI8435_sense_states[0] → SO<0>, HI8435_sense_states[31] → SO<31>
////uint8_t HI8435_sense_states[32] = {0};
////
////// Chip select yardımcıları
////static void HI8435_CS_Low(void)  { HAL_GPIO_WritePin(HI8435_CS_GPIO, HI8435_CS_PIN, GPIO_PIN_RESET); }
////static void HI8435_CS_High(void) { HAL_GPIO_WritePin(HI8435_CS_GPIO, HI8435_CS_PIN, GPIO_PIN_SET); }
////
////static void HI8435_ResetPulse(void)
////{
////    HAL_GPIO_WritePin(HI8435_RESET_GPIO, HI8435_RESET_PIN, GPIO_PIN_RESET);
////    HAL_Delay(1);
////    HAL_GPIO_WritePin(HI8435_RESET_GPIO, HI8435_RESET_PIN, GPIO_PIN_SET);
////    HAL_Delay(10);
////}
////
////// GND/Open Threshold & Hysteresis ayarı – datasheet'e göre tek SPI komutuyla (0x3A) 2 byte gönderilir
////static void HI8435_WriteThresholds(uint8_t hyst_val, uint8_t center_val)
////{
////    uint8_t tx_buf[3] = { 0x3A, hyst_val, center_val };
////    HI8435_CS_Low();
////    HAL_SPI_Transmit(&HI8435_SPI, tx_buf, 3, HI8435_SPI_TIMEOUT);
////    HI8435_CS_High();
////}
////
////// Başlatma (GND/Open modu ve eşik voltajları ayarı)
////void HI8435_InitGNDOpen(void)
////{
////    HI8435_ResetPulse();  // Fiziksel MRB pini üzerinden donanımsal reset
////
////    // Tüm SENSE bank'lerini GND/Open olarak ayarla (PSEN<3:0> = 0b0000)
////    uint8_t tx_data[2] = {0x04, 0x00};  // Komut + PSEN değeri
////
////    HI8435_CS_Low();
////    HAL_SPI_Transmit(&HI8435_SPI, tx_data, 2, HI8435_SPI_TIMEOUT);
////    HI8435_CS_High();
////
////    // Threshold ayarları:
////    // Hysteresis = 3V → 0x03, Center = 5V → 5 / 0.5 = 10 → 0x0A
////    HI8435_WriteThresholds(0x03, 0x0A);
////}
////
////// SPI üzerinden girişleri oku ve diziye yaz (SO<0>...SO<31>)
////void HI8435_ReadAll(void)
////{
////    uint8_t tx_cmd = HI8435_CMD_READ_INPUTS;
////    uint8_t rx_buf[4] = {0};
////
////    HI8435_CS_Low();
////    HAL_SPI_Transmit(&HI8435_SPI, &tx_cmd, 1, HI8435_SPI_TIMEOUT);
////    HAL_SPI_Receive(&HI8435_SPI, rx_buf, 4, HI8435_SPI_TIMEOUT);
////    HI8435_CS_High();
////
////    // Gelen veri: rx_buf[3] = SO<31:24>, ..., rx_buf[0] = SO<7:0>
////    uint32_t combined =
////        ((uint32_t)rx_buf[3] << 24) |
////        ((uint32_t)rx_buf[2] << 16) |
////        ((uint32_t)rx_buf[1] << 8)  |
////        ((uint32_t)rx_buf[0]);
////
////    for (uint8_t i = 0; i < 32; i++) {
////        HI8435_sense_states[i] = (combined >> i) & 0x01;
////    }
////}
////
////// Tek pin okuma (dizi üzerinden)
////uint8_t HI8435_GetPin(uint8_t index)
////{
////    if (index >= 32) return 0;
////    return HI8435_sense_states[index];
////}
//
//
//
///*
// * hi8435.c
// *
// *  Created on: Sep 19, 2025
// *      Author: HASAN DURNA
// */
//
//#include "hi8435.h"
//#include "main.h"
//#include <string.h>
//#include <stdio.h>
//
//extern SPI_HandleTypeDef HI8435_SPI;
//extern UART_HandleTypeDef huart8;
//
//// Son okunan verilerin tutulduğu kullanıcı buffer
//// HI8435_sense_states[0] → SO<0>, HI8435_sense_states[31] → SO<31>
//uint8_t HI8435_sense_states[32] = {0};
//
//// Chip select yardımcıları
//static void HI8435_CS_Low(void)
//{
//    HAL_GPIO_WritePin(HI8435_CS_GPIO, HI8435_CS_PIN, GPIO_PIN_RESET);
//}
//
//static void HI8435_CS_High(void)
//{
//    HAL_GPIO_WritePin(HI8435_CS_GPIO, HI8435_CS_PIN, GPIO_PIN_SET);
//}
//
//static void HI8435_ResetPulse(void)
//{
//    HAL_GPIO_WritePin(HI8435_RESET_GPIO, HI8435_RESET_PIN, GPIO_PIN_RESET);
//    HAL_Delay(1);
//    HAL_GPIO_WritePin(HI8435_RESET_GPIO, HI8435_RESET_PIN, GPIO_PIN_SET);
//    HAL_Delay(10);
//}
//
///*
// * Internal local opcodes
// * Header içine yeni makro eklemiyoruz.
// */
//static const uint8_t HI8435_CMD_READ_CTRL        = 0x82;
//static const uint8_t HI8435_CMD_READ_PSEN        = 0x84;
//static const uint8_t HI8435_CMD_READ_GND_THRESH  = 0xBA;
//static const uint8_t HI8435_CMD_WRITE_PSEN       = 0x04;
//static const uint8_t HI8435_CMD_WRITE_GND_THRESH = 0x3A;
//
///*
// * Low-level SPI helpers
// */
//static HAL_StatusTypeDef HI8435_SPI_Write(const uint8_t *tx, uint16_t len)
//{
//    HI8435_CS_Low();
//    HAL_StatusTypeDef st = HAL_SPI_Transmit(&HI8435_SPI, (uint8_t *)tx, len, HI8435_SPI_TIMEOUT);
//    HI8435_CS_High();
//    return st;
//}
//
//static HAL_StatusTypeDef HI8435_SPI_Read(uint8_t cmd, uint8_t *rx_data, uint16_t data_len)
//{
//    uint8_t tx_buf[8] = {0};
//    uint8_t rx_buf[8] = {0};
//
//    if (data_len > 7) return HAL_ERROR;
//
//    tx_buf[0] = cmd;
//
//    HI8435_CS_Low();
//    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&HI8435_SPI, tx_buf, rx_buf, data_len + 1, HI8435_SPI_TIMEOUT);
//    HI8435_CS_High();
//
//    if (st != HAL_OK) return st;
//
//    /*
//     * rx_buf[0] komut fazında gelen dummy/echo olabilir.
//     * Asıl veri rx_buf[1...] içinde.
//     */
//    for (uint16_t i = 0; i < data_len; i++) {
//        rx_data[i] = rx_buf[i + 1];
//    }
//
//    return HAL_OK;
//}
//
///*
// * GND/Open Threshold & Hysteresis ayarı
// * Datasheet'e göre: 0x3A + 2 byte
// */
//static HAL_StatusTypeDef HI8435_WriteThresholds(uint8_t hyst_val, uint8_t center_val)
//{
//    uint8_t tx_buf[3] = { HI8435_CMD_WRITE_GND_THRESH, hyst_val, center_val };
//    return HI8435_SPI_Write(tx_buf, 3);
//}
//
///*
// * Readback helpers
// * Bunlar header'a eklenmek zorunda değil, burada internal test için var.
// */
//static HAL_StatusTypeDef HI8435_ReadPSEN(uint8_t *psen)
//{
//    if (psen == NULL) return HAL_ERROR;
//    return HI8435_SPI_Read(HI8435_CMD_READ_PSEN, psen, 1);
//}
//
//static HAL_StatusTypeDef HI8435_ReadCtrl(uint8_t *ctrl)
//{
//    if (ctrl == NULL) return HAL_ERROR;
//    return HI8435_SPI_Read(HI8435_CMD_READ_CTRL, ctrl, 1);
//}
//
//static HAL_StatusTypeDef HI8435_ReadGNDThresholds(uint8_t *hyst, uint8_t *center)
//{
//    uint8_t data[2] = {0};
//
//    HAL_StatusTypeDef st = HI8435_SPI_Read(HI8435_CMD_READ_GND_THRESH, data, 2);
//    if (st != HAL_OK) return st;
//
//    if (hyst != NULL)   *hyst   = data[0];
//    if (center != NULL) *center = data[1];
//
//    return HAL_OK;
//}
//
///*
// * Başlatma (GND/Open modu ve eşik voltajları ayarı)
// */
//void HI8435_InitGNDOpen(void)
//{
//    HAL_StatusTypeDef st;
//    uint8_t psen = 0;
//    uint8_t ctrl = 0;
//    uint8_t hys = 0;
//    uint8_t center = 0;
//
//    HI8435_ResetPulse();  // Fiziksel MRB pini üzerinden donanımsal reset
//
//    // Tüm SENSE bank'lerini GND/Open olarak ayarla (PSEN<3:0> = 0b0000)
//    uint8_t tx_data[2] = { HI8435_CMD_WRITE_PSEN, 0x00 };
//
//    st = HI8435_SPI_Write(tx_data, 2);
//    if (st != HAL_OK) {
//        char t[64];
//        snprintf(t, sizeof(t), "HI8435 PSEN write fail: %d\r\n", st);
//        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
//        return;
//    }
//
//    // Threshold ayarları
//    // Hysteresis = 3V → 0x03
//    // Center = 5V → 0x0A
//    st = HI8435_WriteThresholds(0x03, 0x0A);
//    if (st != HAL_OK) {
//        char t[64];
//        snprintf(t, sizeof(t), "HI8435 TH write fail: %d\r\n", st);
//        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
//        return;
//    }
//
//    // İsteğe bağlı debug readback
//    if (HI8435_ReadPSEN(&psen) == HAL_OK &&
//        HI8435_ReadCtrl(&ctrl) == HAL_OK &&
//        HI8435_ReadGNDThresholds(&hys, &center) == HAL_OK)
//    {
//        char t[96];
//        snprintf(t, sizeof(t),
//                 "HI8435 PSEN:%02X CTRL:%02X HYS:%02X CEN:%02X\r\n",
//                 psen, ctrl, hys, center);
//        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
//    }
//}
//
///*
// * SPI üzerinden girişleri oku ve diziye yaz (SO<0>...SO<31>)
// * GND/Open mod:
// *  0 = OPEN / >VTHI
// *  1 = <=VTLO (GND)
// */
//HAL_StatusTypeDef HI8435_ReadAll(void)
//{
//    uint8_t raw_bytes[4] = {0};
//
//    HAL_StatusTypeDef st = HI8435_SPI_Read(HI8435_CMD_READ_INPUTS, raw_bytes, 4);
//    if (st != HAL_OK) {
//        return st;
//    }
//
//
//
//
//    uint32_t combined =
//        ((uint32_t)raw_bytes[0] << 24) |
//        ((uint32_t)raw_bytes[1] << 16) |
//        ((uint32_t)raw_bytes[2] << 8)  |
//        ((uint32_t)raw_bytes[3]);
//
//    for (uint8_t i = 0; i < 32; i++) {
//        HI8435_sense_states[i] = (combined >> i) & 0x01;
//    }
//
//    return HAL_OK;
//}
//
///*
// * Tek pin okuma (dizi üzerinden)
// */
//uint8_t HI8435_GetPin(uint8_t index)
//{
//    if (index >= 32) return 0;
//    return HI8435_sense_states[index];
//}







#include "hi8435.h"
#include "main.h"
#include <string.h>
#include <stdio.h>

extern SPI_HandleTypeDef HI8435_SPI;
extern UART_HandleTypeDef huart8;

uint8_t HI8435_sense_states[32] = {0};

static void HI8435_CS_Low(void)
{
    HAL_GPIO_WritePin(HI8435_CS_GPIO, HI8435_CS_PIN, GPIO_PIN_RESET);
}

static void HI8435_CS_High(void)
{
    HAL_GPIO_WritePin(HI8435_CS_GPIO, HI8435_CS_PIN, GPIO_PIN_SET);
}

static void HI8435_ResetPulse(void)
{
    HAL_GPIO_WritePin(HI8435_RESET_GPIO, HI8435_RESET_PIN, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(HI8435_RESET_GPIO, HI8435_RESET_PIN, GPIO_PIN_SET);
    HAL_Delay(10);
}

static HAL_StatusTypeDef HI8435_SPI_Write(const uint8_t *tx, uint16_t len)
{
    HI8435_CS_Low();
    HAL_StatusTypeDef st = HAL_SPI_Transmit(&HI8435_SPI, (uint8_t *)tx, len, HI8435_SPI_TIMEOUT);
    HI8435_CS_High();
    return st;
}

static HAL_StatusTypeDef HI8435_SPI_Read(uint8_t cmd, uint8_t *rx_data, uint16_t data_len)
{
    uint8_t tx_buf[8] = {0};
    uint8_t rx_buf[8] = {0};

    if (data_len > 7) return HAL_ERROR;

    tx_buf[0] = cmd;

    HI8435_CS_Low();
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&HI8435_SPI, tx_buf, rx_buf,
                                                    data_len + 1, HI8435_SPI_TIMEOUT);
    HI8435_CS_High();

    if (st != HAL_OK) return st;

    for (uint16_t i = 0; i < data_len; i++) {
        rx_data[i] = rx_buf[i + 1];
    }

    return HAL_OK;
}

static HAL_StatusTypeDef HI8435_WriteThresholds(uint8_t hyst_val, uint8_t center_val)
{
    uint8_t tx_buf[3] = { 0x3A, hyst_val, center_val };
    return HI8435_SPI_Write(tx_buf, 3);
}

static HAL_StatusTypeDef HI8435_ReadPSEN(uint8_t *psen)
{
    if (psen == NULL) return HAL_ERROR;
    return HI8435_SPI_Read(0x84, psen, 1);
}

static HAL_StatusTypeDef HI8435_ReadGNDThresholds(uint8_t *hyst, uint8_t *center)
{
    if (hyst == NULL || center == NULL) return HAL_ERROR;
    uint8_t data[2] = {0};
    HAL_StatusTypeDef st = HI8435_SPI_Read(0xBA, data, 2);
    if (st != HAL_OK) return st;
    *hyst   = data[0];
    *center = data[1];
    return HAL_OK;
}

void HI8435_InitGNDOpen(void)
{
    HAL_StatusTypeDef st;
    uint8_t psen = 0, hyst = 0, center = 0;

    HI8435_ResetPulse();

    // PSEN → tüm banklar GND/Open
    uint8_t tx_psen[2] = { 0x04, 0x00 };
    st = HI8435_SPI_Write(tx_psen, 2);
    if (st != HAL_OK) {
        char t[64];
        snprintf(t, sizeof(t), "HI8435 PSEN write fail: %d\r\n", st);
        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
        return;
    }

    // Threshold: HYS=0x03 (3V), CENTER=0x0A (5V)		0x0E  7V
    // VTHI = 6.5V, VTLO = 3.5V
    st = HI8435_WriteThresholds(0x01, 0x0E);	// hyst 1, center 7,  vthi 7.5, vtl 6.5 oldu
    if (st != HAL_OK) {
        char t[64];
        snprintf(t, sizeof(t), "HI8435 TH write fail: %d\r\n", st);
        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
        return;
    }

    // Readback — doğrulama
    if (HI8435_ReadPSEN(&psen) == HAL_OK &&
        HI8435_ReadGNDThresholds(&hyst, &center) == HAL_OK)
    {
        char t[80];
        snprintf(t, sizeof(t),
                 "HI8435 PSEN:%02X HYS:%02X CENTER:%02X\r\n",
                 psen, hyst, center);
        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
    }
    else
    {
        char t[] = "HI8435 readback fail\r\n";
        HAL_UART_Transmit(&huart8, (uint8_t *)t, strlen(t), 100);
    }
}

HAL_StatusTypeDef HI8435_ReadAll(void)
{
    uint8_t raw_bytes[4] = {0};

    HAL_StatusTypeDef st = HI8435_SPI_Read(HI8435_CMD_READ_INPUTS, raw_bytes, 4);
    if (st != HAL_OK) return st;

    uint32_t combined =
        ((uint32_t)raw_bytes[0] << 24) |
        ((uint32_t)raw_bytes[1] << 16) |
        ((uint32_t)raw_bytes[2] << 8)  |
        ((uint32_t)raw_bytes[3]);

    for (uint8_t i = 0; i < 32; i++) {
        HI8435_sense_states[i] = (combined >> i) & 0x01;
    }

    return HAL_OK;
}

uint8_t HI8435_GetPin(uint8_t index)
{
    if (index >= 32) return 0;
    return HI8435_sense_states[index];
}

