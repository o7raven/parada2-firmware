#include "radio.h"
#include "communication/logging.h"
#include "system/state_machine.h"
#include "system/status.h"
#include <sys/types.h>
#include "config/hardware_config.h"
#include "drivers/SPI/spi.h"
#include "drivers/sx1278/sx1278_pico.h"

static size_t packet_size = sizeof(packet_t);
status_t send_packet(packet_t *sys_packet){
    if (sys_packet == NULL) {
        return STATUS_ERROR;
    }

    size_t packet_size = sizeof(packet_t);

    log_info(
        "Sending packet, size: %d bytes",
        (int)packet_size
    );

    int result = sx1278_transmit(
        (const uint8_t *)sys_packet,
        packet_size,
        5000
    );

    if (result != SX1278_OK) {

      log_info("SX1278 transmission failed: %d", result);

      return STATUS_ERROR;
    }

    log_success("SX1278 transmission successful");

    return STATUS_OK;
}

// @Note : ADD CONTEXT
status_t radio_init(system_context_t* ctx){


   int result = sx1278_init();
   uint8_t version = sx1278_get_version();
   log_info("SX1278 version: 0x%02X", version);

    if (result != SX1278_OK && version != 0x12) {
        log_error("SX1278 initialization failed", result);
        return STATUS_ERROR;
    }

    log_success("SX1278 initialized successfully");

    return STATUS_OK;
}

uint8_t test_sx1278(spi_inst_t *spi, uint cs_pin) {

    uint8_t address = 0x42;
    uint8_t version = 0;

    gpio_put(cs_pin, 0);

    spi_write_blocking(spi, &address, 1);

    spi_read_blocking(spi, 0x00, &version, 1);

    gpio_put(cs_pin, 1);

    return version;
}
void sx1278_debug_test(void) {
    gpio_put(PIN_RADIO_RESET, 0);
sleep_ms(10);

gpio_put(PIN_RADIO_RESET, 1);
sleep_ms(10);

    uint8_t address = 0x42;
    uint8_t version = 0x00;

    // Ensure SD card is deselected
   // gpio_put(PIN_CS, 1);

    // Select SX1278
    gpio_put(PIN_RADIO_CS, 0);

    log_info("NSS state: %d", gpio_get(PIN_RADIO_CS));

    spi_write_blocking(SPI_PORT, &address, 1);
    spi_read_blocking(SPI_PORT, 0x00, &version, 1);

    gpio_put(PIN_RADIO_CS, 1);

    log_info("VERSION: 0x%02X", version);
}

