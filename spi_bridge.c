#include "spi_bridge.h"
#include "comm_protocol.h"
#include "main.h"

#include <string.h>

extern SPI_HandleTypeDef hspi2;
extern SPI_HandleTypeDef hspi3;
extern SPI_HandleTypeDef hspi4;
extern UART_HandleTypeDef huart8;

static uint8_t spi_bridge_active       = 0;
static uint8_t spi_bridge_selected_bus = 0;

static void cs_low(uint8_t bus_id)
{
    switch (bus_id)
    {
        case SPI_BUS_2: HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET); break;
        case SPI_BUS_3: HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET); break;
        case SPI_BUS_4: HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_RESET); break;
        default: break;
    }
}

static void cs_high(uint8_t bus_id)
{
    switch (bus_id)
    {
        case SPI_BUS_2: HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET); break;
        case SPI_BUS_3: HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET); break;
        case SPI_BUS_4: HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_SET); break;
        default: break;
    }
}

static void deselect_all_cs(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_SET);
}

static SPI_HandleTypeDef *get_spi_handle(uint8_t bus_id)
{
    switch (bus_id)
    {
        case SPI_BUS_2: return &hspi2;
        case SPI_BUS_3: return &hspi3;
        case SPI_BUS_4: return &hspi4;
        default:        return NULL;
    }
}

static uint8_t is_valid_bus(uint8_t spi_id)
{
    return (spi_id == SPI_BUS_2 || spi_id == SPI_BUS_3 || spi_id == SPI_BUS_4);
}

static void send_spi_response(uint8_t addr,
                              uint8_t subcmd,
                              uint8_t status,
                              uint8_t spi_id,
                              const uint8_t *payload,
                              uint8_t payload_len)
{
    uint8_t datalen = 4 + payload_len;
    uint8_t frame[6 + 4 + SPI_BRIDGE_MAX_PAYLOAD];
    uint8_t idx = 0;

    frame[idx++] = START_BYTE;
    frame[idx++] = addr;
    frame[idx++] = CMD_SPI_BRIDGE;
    frame[idx++] = datalen;
    frame[idx++] = subcmd;
    frame[idx++] = status;
    frame[idx++] = spi_id;
    frame[idx++] = payload_len;

    if (payload != NULL && payload_len > 0)
    {
        memcpy(&frame[idx], payload, payload_len);
        idx += payload_len;
    }

    frame[idx++] = calculate_crc8_atm(&frame[1], 3 + datalen);
    frame[idx++] = END_BYTE;

    HAL_UART_Transmit(&huart8, frame, idx, UART_TX_TIMEOUT);
}

static void handle_enter(uint8_t addr, uint8_t *data, uint8_t datalen)
{
    if (datalen != 2)
    {
        send_spi_response(addr, SUBCMD_SPI_ENTER, STATUS_SPI_INVALID_LEN, 0x00, NULL, 0);
        return;
    }

    uint8_t spi_id = data[1];

    if (!is_valid_bus(spi_id))
    {
        send_spi_response(addr, SUBCMD_SPI_ENTER, STATUS_SPI_INVALID_BUS, spi_id, NULL, 0);
        return;
    }

    if (spi_bridge_active)
    {
        send_spi_response(addr, SUBCMD_SPI_ENTER, STATUS_SPI_ALREADY_IN_MODE,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    deselect_all_cs();
    spi_bridge_selected_bus = spi_id;
    spi_bridge_active = 1;

    send_spi_response(addr, SUBCMD_SPI_ENTER, STATUS_SPI_OK, spi_id, NULL, 0);
}

static void handle_txrx(uint8_t addr, uint8_t *data, uint8_t datalen)
{
    if (!spi_bridge_active)
    {
        send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_NOT_IN_MODE, 0x00, NULL, 0);
        return;
    }

    if (datalen < 2)
    {
        send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_MISSING_ARG,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    uint8_t tx_len = data[1];

    if (tx_len == 0 || tx_len > SPI_BRIDGE_MAX_PAYLOAD)
    {
        send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_PAYLOAD_TOO_LONG,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    if (datalen != (uint8_t)(2 + tx_len))
    {
        send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_INVALID_LEN,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    SPI_HandleTypeDef *hspi = get_spi_handle(spi_bridge_selected_bus);
    if (hspi == NULL)
    {
        send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_INVALID_BUS,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    uint8_t *tx_buf = &data[2];
    uint8_t rx_buf[SPI_BRIDGE_MAX_PAYLOAD];
    memset(rx_buf, 0x00, sizeof(rx_buf));

    deselect_all_cs();
    cs_low(spi_bridge_selected_bus);

    HAL_StatusTypeDef hal_status =
        HAL_SPI_TransmitReceive(hspi, tx_buf, rx_buf, tx_len, SPI_BRIDGE_TIMEOUT_MS);

    cs_high(spi_bridge_selected_bus);

    if (hal_status != HAL_OK)
    {
        send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_TRANSFER_ERROR,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    send_spi_response(addr, SUBCMD_SPI_TXRX, STATUS_SPI_OK,
                      spi_bridge_selected_bus, rx_buf, tx_len);
}

static void handle_rx(uint8_t addr, uint8_t *data, uint8_t datalen)
{
    if (!spi_bridge_active)
    {
        send_spi_response(addr, SUBCMD_SPI_RX, STATUS_SPI_NOT_IN_MODE, 0x00, NULL, 0);
        return;
    }

    if (datalen != 2)
    {
        send_spi_response(addr, SUBCMD_SPI_RX, STATUS_SPI_INVALID_LEN,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    uint8_t rx_len = data[1];

    if (rx_len == 0 || rx_len > SPI_BRIDGE_MAX_PAYLOAD)
    {
        send_spi_response(addr, SUBCMD_SPI_RX, STATUS_SPI_PAYLOAD_TOO_LONG,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    SPI_HandleTypeDef *hspi = get_spi_handle(spi_bridge_selected_bus);
    if (hspi == NULL)
    {
        send_spi_response(addr, SUBCMD_SPI_RX, STATUS_SPI_INVALID_BUS,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    uint8_t tx_dummy[SPI_BRIDGE_MAX_PAYLOAD];
    uint8_t rx_buf[SPI_BRIDGE_MAX_PAYLOAD];

    memset(tx_dummy, SPI_BRIDGE_DUMMY_BYTE, rx_len);
    memset(rx_buf, 0x00, sizeof(rx_buf));

    deselect_all_cs();
    cs_low(spi_bridge_selected_bus);

    HAL_StatusTypeDef hal_status =
        HAL_SPI_TransmitReceive(hspi, tx_dummy, rx_buf, rx_len, SPI_BRIDGE_TIMEOUT_MS);

    cs_high(spi_bridge_selected_bus);

    if (hal_status != HAL_OK)
    {
        send_spi_response(addr, SUBCMD_SPI_RX, STATUS_SPI_TRANSFER_ERROR,
                          spi_bridge_selected_bus, NULL, 0);
        return;
    }

    send_spi_response(addr, SUBCMD_SPI_RX, STATUS_SPI_OK,
                      spi_bridge_selected_bus, rx_buf, rx_len);
}

static void handle_exit(uint8_t addr)
{
    if (!spi_bridge_active)
    {
        send_spi_response(addr, SUBCMD_SPI_EXIT, STATUS_SPI_NOT_IN_MODE, 0x00, NULL, 0);
        return;
    }

    uint8_t old_bus = spi_bridge_selected_bus;

    cs_high(spi_bridge_selected_bus);
    deselect_all_cs();

    spi_bridge_active = 0;
    spi_bridge_selected_bus = 0;

    send_spi_response(addr, SUBCMD_SPI_EXIT, STATUS_SPI_OK, old_bus, NULL, 0);
}

void spi_bridge_handle(uint8_t addr, uint8_t *data, uint8_t datalen)
{
    if (datalen < 1)
    {
        send_spi_response(addr, 0x00, STATUS_SPI_MISSING_ARG, 0x00, NULL, 0);
        return;
    }

    switch (data[0])
    {
        case SUBCMD_SPI_ENTER: handle_enter(addr, data, datalen); break;
        case SUBCMD_SPI_TXRX:  handle_txrx(addr, data, datalen);  break;
        case SUBCMD_SPI_RX:    handle_rx(addr, data, datalen);    break;
        case SUBCMD_SPI_EXIT:  handle_exit(addr);                 break;

        default:
            send_spi_response(addr, data[0], STATUS_SPI_UNKNOWN_SUBCMD, 0x00, NULL, 0);
            break;
    }
}

bool spi_bridge_is_active(void)
{
    return (spi_bridge_active != 0);
}
