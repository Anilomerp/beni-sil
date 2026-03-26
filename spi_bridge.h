#ifndef SPI_BRIDGE_H
#define SPI_BRIDGE_H

#include <stdint.h>
#include <stdbool.h>

#define CMD_SPI_BRIDGE              0x70

#define SUBCMD_SPI_ENTER            0x01
#define SUBCMD_SPI_TXRX             0x02
#define SUBCMD_SPI_RX               0x03
#define SUBCMD_SPI_EXIT             0x04

#define SPI_BUS_2                   0x02
#define SPI_BUS_3                   0x03
#define SPI_BUS_4                   0x04

#define STATUS_SPI_OK               0x00
#define STATUS_SPI_NOT_IN_MODE      0x01
#define STATUS_SPI_INVALID_BUS      0x02
#define STATUS_SPI_TRANSFER_ERROR   0x03
#define STATUS_SPI_MISSING_ARG      0x04
#define STATUS_SPI_PAYLOAD_TOO_LONG 0x05
#define STATUS_SPI_ALREADY_IN_MODE  0x06
#define STATUS_SPI_UNKNOWN_SUBCMD   0x07
#define STATUS_SPI_INVALID_LEN      0x08

#define SPI_BRIDGE_MAX_PAYLOAD      32
#define SPI_BRIDGE_TIMEOUT_MS       100
#define SPI_BRIDGE_DUMMY_BYTE       0xFF

void spi_bridge_handle(uint8_t addr, uint8_t *data, uint8_t datalen);
bool spi_bridge_is_active(void);

#endif