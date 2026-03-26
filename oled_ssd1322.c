/*
 * oled_ssd1322.c
 *
 *  Created on: Sep 19, 2025
 *      Author: HASAN DURNA
 */

#include "oled_ssd1322.h"
#include "pwm_driver.h"
#include "font6x8.h"
#include "main.h"

#include <string.h>
#include <stdio.h>

extern uint8_t device_address;
extern int max_temp;


/* Inline kontrol helper'ları */
static inline void CS_LOW (void) { HAL_GPIO_WritePin(SSD1322_CS_Port,  SSD1322_CS_Pin,  GPIO_PIN_RESET); }
static inline void CS_HIGH(void) { HAL_GPIO_WritePin(SSD1322_CS_Port,  SSD1322_CS_Pin,  GPIO_PIN_SET);   }
static inline void DC_CMD (void) { HAL_GPIO_WritePin(SSD1322_DC_Port,  SSD1322_DC_Pin,  GPIO_PIN_RESET); }
static inline void DC_DAT (void) { HAL_GPIO_WritePin(SSD1322_DC_Port,  SSD1322_DC_Pin,  GPIO_PIN_SET);   }
static inline void DEBUG_TOGGLE(void) { HAL_GPIO_TogglePin(DEBUG_PIN_PORT, DEBUG_PIN_PIN); }
static inline void DEBUG_HIGH(void) { HAL_GPIO_WritePin(DEBUG_PIN_PORT, DEBUG_PIN_PIN, GPIO_PIN_SET); }
static inline void DEBUG_LOW(void)  { HAL_GPIO_WritePin(DEBUG_PIN_PORT, DEBUG_PIN_PIN, GPIO_PIN_RESET); }

/* SPI ile gönderim (retry) */
static HAL_StatusTypeDef ssd1322_spi_tx(const uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef ret;
    for (int attempt = 0; attempt < SSD1322_SPI_RETRY_MAX; ++attempt) {
        ret = HAL_SPI_Transmit(&hspi2, (uint8_t*)data, len, 100);
        if (ret == HAL_OK) return HAL_OK;
        HAL_Delay(1);
    }
    return ret;
}

/* Komut gönderimi */
void SSD1322_SendCommand(uint8_t cmd)
{
    DC_CMD();
    CS_LOW();
    ssd1322_spi_tx(&cmd, 1);
    CS_HIGH();
}

/* Komut + veri */
void SSD1322_SendCommandWithData(uint8_t cmd, const uint8_t *data, uint16_t len)
{
    DC_CMD();
    CS_LOW();
    ssd1322_spi_tx(&cmd, 1);
    if (len) {
        DC_DAT();
        ssd1322_spi_tx(data, len);
    }
    CS_HIGH();
}

/* Reset palsi */
static void SSD1322_Reset(void)
{
    HAL_GPIO_WritePin(SSD1322_RST_Port, SSD1322_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(150);
    HAL_GPIO_WritePin(SSD1322_RST_Port, SSD1322_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(150);
}

/* Kolon/satır ayarları */
void SSD1322_SetColumn(uint8_t a, uint8_t b)
{
    SSD1322_SendCommandWithData(0x15, (uint8_t[]){a, b}, 2);
}

void SSD1322_SetRow(uint8_t a, uint8_t b)
{
    SSD1322_SendCommandWithData(0x75, (uint8_t[]){a, b}, 2);
}

/* Display ON/OFF */
void SSD1322_DisplayOnOff(bool on)
{
    if (on) SSD1322_SendCommand(0xAF);
    else   SSD1322_SendCommand(0xAE);
}

/* Başlatma sekansı */
void SSD1322_Init(void)
{
    SSD1322_Reset();

    SSD1322_DisplayOnOff(false);

    SSD1322_SendCommandWithData(0xFD, (uint8_t[]){0x12},1);    // Command Lock
    SSD1322_SendCommandWithData(0xB3, (uint8_t[]){0x91},1);    // Display Clock
    SSD1322_SendCommandWithData(0xCA, (uint8_t[]){0x3F},1);    // MUX Ratio
    SSD1322_SendCommandWithData(0xA2, (uint8_t[]){0x00},1);    // Display Offset
    SSD1322_SendCommandWithData(0xAB, (uint8_t[]){0x01},1);    // Function Select (internal VDD)
    SSD1322_SendCommandWithData(0xA1, (uint8_t[]){0x00},1);    // Start Line

    SSD1322_SendCommandWithData(0xA0, (uint8_t[]){0x16,0x11},2);  // Remap

    SSD1322_SendCommandWithData(0xC7, (uint8_t[]){0x0F},1);    // Master Contrast
    SSD1322_SendCommandWithData(0xC1, (uint8_t[]){0x9F},1);    // Contrast

    SSD1322_SendCommandWithData(0xB1, (uint8_t[]){0x72},1);    // Phase Length
    SSD1322_SendCommandWithData(0xBB, (uint8_t[]){0x1F},1);    // Precharge Voltage
    SSD1322_SendCommandWithData(0xB4, (uint8_t[]){0xA0,0xFD},2);// Display Enhancement A (VSL)
    SSD1322_SendCommandWithData(0xBE, (uint8_t[]){0x04},1);    // VCOMH

    SSD1322_SendCommand(0xA6);               // Normal Display
    SSD1322_SendCommand(0xA9);               // Exit Partial
    SSD1322_SendCommandWithData(0xD1, (uint8_t[]){0xA2,0x20},2); // Display Enhancement B
    SSD1322_SendCommandWithData(0xB5, (uint8_t[]){0x00},1);     // GPIO
    SSD1322_SendCommand(0xB9);               // Default Grayscale
    SSD1322_SendCommandWithData(0xB6, (uint8_t[]){0x08},1);     // 2nd Precharge

    SSD1322_DisplayOnOff(true);
}

/* Framebuffer: 2-bit grayscale (0..3), 64 satır x 128 kolon */
 uint8_t framebuf[64][256];

/* 2-bit -> byte mapping */
static inline uint8_t gray2byte(uint8_t g) {
    switch (g & 0x03) {
        case 0: return 0x00;
        case 1: return 0x55;
        case 2: return 0xAA;
        case 3: return 0xFF;
        default: return 0x00;
    }
}

/* Framebuffer'ı GDDRAM'a yazar */
void SSD1322_RefreshFromFramebuffer(void)
{
    SSD1322_SetColumn(0x00, 0x7F);
    SSD1322_SetRow(0x00, 0x3F);
    SSD1322_SendCommand(0x5C); // Write RAM

    uint8_t linebuf[256];
    memset(&linebuf, 0, sizeof(linebuf));
    for (int row = 0; row < 64; row++) {
        for (int col = 0; col < 256; col++) {		// bura 128 idi önceden
            uint8_t b = gray2byte(framebuf[row][col]);
            linebuf[col] = b;
        }
        DC_DAT();
        CS_LOW();
        ssd1322_spi_tx(linebuf, sizeof(linebuf));
        CS_HIGH();
    }
}
void DrawText(const char *s, int y)
{
	 int len = strlen(s);
	    int x0 = 56;			// soldan 56 pixel boşluk bırakak yazıyor

	    for (int i = 0; i < len; i++) {
	        SSD1322_DrawChar(x0 + i * 6, y, s[i]);
	    }
}

//
///* Basit karakter çizimi (6x8) */
//void SSD1322_DrawChar(int x, int y, char c)
//{
//    if (c < 32 || c > 127) return;
//    const uint8_t *glyph = Font6x8[c - 32];
//
//    for (int col = 0; col < 6; col++) {
//        int fx = x + col;
//        if (fx < 0 || fx >= 256) continue;
//        uint8_t column_bits = glyph[col];
//        for (int row = 0; row < 8; row++) {
//            int fy = y + row;
//            if (fy < 0 || fy >= 64) continue;
//            uint8_t pixel_on = (column_bits >> row) & 0x01;
//            framebuf[fy][fx] = pixel_on ? 3 : 0;
//        }
//    }
//}

/* Basit karakter çizimi (6x8) */
void SSD1322_DrawChar(int x, int y, char c)
{
    const uint8_t *glyph;

    // Derece sembolü (°) için özel bitmap
    static const uint8_t degreeChar[6] = {
        0x06, 0x09, 0x09, 0x06, 0x00, 0x00
    };

    // Karakter seçimi
    if ((uint8_t)c == 176) {
        glyph = degreeChar; // '°' sembolü
    }
    else if (c >= 32 && c <= 127) {
        glyph = Font6x8[c - 32];
    }
    else {
        glyph = Font6x8[0]; // Boş karakter
    }

    // Piksel çizimi
    for (int col = 0; col < 6; col++) {
        int fx = x + col;
        if (fx < 0 || fx >= 256) continue;
        uint8_t column_bits = glyph[col];
        for (int row = 0; row < 8; row++) {
            int fy = y + row;
            if (fy < 0 || fy >= 64) continue;
            uint8_t pixel_on = (column_bits >> row) & 0x01;
            framebuf[fy][fx] = pixel_on ? 3 : 0;
        }
    }
}



/* Ekranı framebuffer üzerinden temizle */
void SSD1322_Clear(void)
{
    for (int r=0; r<64; r++)
        for (int c=0; c<256; c++)
            framebuf[r][c] = 0;
    SSD1322_RefreshFromFramebuffer();
}

/* Offset ile kaydırmalı string çizimi (yatay scroll) */
void SSD1322_DrawStringAtOffset(const char *s, int y, int offset)
{
    // Sadece o satırı temizle
    for (int row = y; row < y + 8; row++)
        for (int col = 0; col < 128; col++)
            if (row >= 0 && row < 64)
                framebuf[row][col] = 0;

    int x = -offset;
    for (int i = 0; s[i]; i++) {
        SSD1322_DrawChar(x, y, s[i]);
        x += 7; // 6px + 1 boşluk
    }
}



/* Framebuffer'ı sıfırlamak için helper */
void SSD1322_ClearFramebuffer(void)
{
    // static framebuf bu dosyada tanımlı olduğu için direkt erişebiliyoruz
    for (int r = 0; r < 64; r++) {
        for (int c = 0; c < 128; c++) {
            framebuf[r][c] = 0;
        }
    }
}

void ClearTextLine(int y)
{
    for (int row = y; row < y + 8; row++)
        for (int col = 0; col < 256; col++)
            framebuf[row][col] = 0;
}

void SSD1322_RefreshLine(uint8_t y)
{
    if (y >= 64) return; // Hatalı satır koruması

    SSD1322_SetColumn(0x00, 0x7F);          // Tüm sütunlar
    SSD1322_SetRow(y, y + 7);               // Sadece bu 8px yüksekliğinde alan

    SSD1322_SendCommand(0x5C);              // RAM write

    uint8_t linebuf[256];

    for (int row = y; row < y + 8; row++) {
        for (int col = 0; col < 256; col++) {
            linebuf[col] = gray2byte(framebuf[row][col]);
        }

        DC_DAT();
        CS_LOW();
        ssd1322_spi_tx(linebuf, sizeof(linebuf));
        CS_HIGH();
    }
}

void OLED_DrawStatusScreen(void)
{
    char line1[32];
    char line2[32];
    char line3[32];

    snprintf(line1, sizeof(line1), "ADDR: 0x%02X           ", device_address);

    snprintf(line2, sizeof(line2), "MAX TEMP: %d°C        ", max_temp);

    if (FanControl_IsManualMode()) {
        uint8_t percent = FanControl_GetManualSpeedPercent();
        snprintf(line3, sizeof(line3), "FAN: MANUAL %% %d         ", percent);
    } else {
        snprintf(line3, sizeof(line3), "FAN: AUTO           ");
    }

    // Çizim
    SSD1322_ClearFramebuffer();
    DrawText(line1, 0);
    DrawText(line2, 20);
    DrawText(line3, 40);
    SSD1322_RefreshFromFramebuffer();
}
