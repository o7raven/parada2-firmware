
#ifndef SX1278_PICO_H
#define SX1278_PICO_H

#include <stdint.h>
#include <stddef.h>


#define SX1278_OK          0
#define SX1278_ERROR      -1
#define SX1278_TIMEOUT    -2
#define SX1278_INVALID    -3

int sx1278_init(void);

int sx1278_transmit(
    const uint8_t *data,
    size_t length,
    uint32_t timeout_ms
);

uint8_t sx1278_get_version(void);


#endif // SX1278_PICO_H