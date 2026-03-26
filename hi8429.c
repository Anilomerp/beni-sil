
#include "hi8429.h"
#include "stm32h7xx_hal.h"

#include <stdbool.h>

extern SPI_HandleTypeDef hspi4;
extern UART_HandleTypeDef huart8;

uint8_t HI8429_sense_states[8] = {0};


static void HI8429_Select(void)
{
    HAL_GPIO_WritePin(HI8429_CS_GPIO_Port, HI8429_CS_Pin, GPIO_PIN_RESET);
}

static void HI8429_Deselect(void)
{
    HAL_GPIO_WritePin(HI8429_CS_GPIO_Port, HI8429_CS_Pin, GPIO_PIN_SET);
}


static void HI8429_SetFunction(uint8_t sel0, uint8_t sel1)
{
    HAL_GPIO_WritePin(HI8429_SEL_GPIO_Port, HI8429_SEL0_Pin,
                      sel0 ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(HI8429_SEL_GPIO_Port, HI8429_SEL1_Pin,
                      sel1 ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_Delay(1);
}


void HI8429_HardwareReset(void)
{
    HAL_GPIO_WritePin(HI8429_MR_GPIO_Port, HI8429_MR_Pin, GPIO_PIN_RESET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(HI8429_MR_GPIO_Port, HI8429_MR_Pin, GPIO_PIN_SET);
    HAL_Delay(1);
}


void HI8429_Init_GND_Open_Mode(void)
{
    HI8429_HardwareReset();
    HI8429_Deselect();


    uint8_t cfg_tx[2] = {0x00, 0xFF};

//
//    uint16_t cfg = 0x0FF;
//
//    uint8_t tx[2] = {
//        (cfg >> 1) & 0xFF,   // 0x7F
//        (cfg << 7) & 0x80    // 0x80
//    };






    HI8429_SetFunction(0, 0);   /* SEL1=0, SEL0=0 → Config Register */
    HI8429_Select();
    HAL_SPI_Transmit(&hspi4, cfg_tx, 2, HI8429_TIMEOUT);
    HI8429_Deselect();

    HAL_Delay(1);


    HI8429_Set_Thresholds(0x3F, 0x37);
  //  HI8429_Set_Thresholds(0x0A, 0x22);   /* VDD=12V için: GLO=D10, GHI=D34 */
    									// 2,82   6V

    HAL_Delay(1);
}


//void HI8429_Set_Thresholds(uint8_t glo_code, uint8_t ghi_code)
//{
//    uint32_t threshold = 0;
//
//    /* VH ve VL sıfır (Supply/Open kullanılmıyor) */
//    threshold |= (uint32_t)(0x00      & 0x3F) << 18;  /* VH[5:0] */
//    threshold |= (uint32_t)(0x00      & 0x3F) << 12;  /* VL[5:0] */
//    threshold |= (uint32_t)(ghi_code  & 0x3F) << 6;   /* GH[5:0] */
//    threshold |= (uint32_t)(glo_code  & 0x3F) << 0;   /* GL[5:0] */
//
//    uint8_t tx[3] = {
//        (uint8_t)((threshold >> 16) & 0xFF),  /* T24..T17 */
//        (uint8_t)((threshold >>  8) & 0xFF),  /* T16..T9  */
//        (uint8_t)( threshold        & 0xFF)   /* T8 ..T1  */
//    };
//
//    HI8429_SetFunction(0, 1);   /* SEL1=1, SEL0=0 → Threshold Register */
//    HI8429_Select();
//    HAL_SPI_Transmit(&hspi4, tx, 3, HI8429_TIMEOUT);
//    HI8429_Deselect();
//}


void HI8429_Set_Thresholds(uint8_t glo_code, uint8_t ghi_code)
{
    uint32_t threshold = 0;

    threshold |= (uint32_t)(glo_code & 0x3F) << 18;  /* GH[5:0] T24:19 */
    threshold |= (uint32_t)(ghi_code & 0x3F) << 12;  /* GL[5:0] T18:13 */
    threshold |= (uint32_t)(0x00     & 0x3F) << 6;   /* VL[5:0] T12:7  */
    threshold |= (uint32_t)(0x00     & 0x3F) << 0;   /* VH[5:0] T6:1   */

    uint8_t tx[3] = {
        (uint8_t)((threshold >> 16) & 0xFF),
        (uint8_t)((threshold >>  8) & 0xFF),
        (uint8_t)( threshold        & 0xFF)
    };

    // İlk yazma
    HI8429_SetFunction(0, 1);
    HI8429_Select();
    HAL_SPI_Transmit(&hspi4, tx, 3, HI8429_TIMEOUT);
    HI8429_Deselect();
    HAL_Delay(1);

    // Readback: aynı değeri tekrar gönder, rx = az önce yazılan değer
    uint8_t rx[3] = {0};
    HI8429_Select();
    HAL_SPI_TransmitReceive(&hspi4, tx, rx, 3, HI8429_TIMEOUT);
    HI8429_Deselect();

    // return (rx[0] == tx[0] && rx[1] == tx[1] && rx[2] == tx[2]);
}

HAL_StatusTypeDef HI8429_Read_States(void)
{
    uint8_t rx = 0;
    uint8_t tx = 0x00;   /* dummy */

    HI8429_SetFunction(1, 0);   /* SEL1=0, SEL0=1 → Data Read */

    HI8429_Select();
    HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(&hspi4, &tx, &rx, 1, HI8429_TIMEOUT);
    HI8429_Deselect();

    if (st != HAL_OK)
        return st;

    HAL_UART_Transmit(&huart8, &rx , 1, 10);

    for (uint8_t i = 0; i < 8; i++)
        HI8429_sense_states[i] = (rx >> i) & 1;

    return HAL_OK;
}


uint8_t HI8429_GetPin(uint8_t index)
{
    if (index >= HI8429_NUM_CHANNELS) return 0;
    return HI8429_sense_states[index];
}
