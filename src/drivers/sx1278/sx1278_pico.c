
#include "sx1278_pico.h"

#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#include <stddef.h>
#include <stdint.h>

#define SPI_PORT spi0

#define PIN_MISO 20
#define PIN_SCK 18
#define PIN_MOSI 19

#define PIN_CS 17
#define PIN_DIO0 21
#define PIN_RESET 22

#define SPI_BAUDRATE 1000000

// SX1278 registers

#define REG_FIFO 0x00
#define REG_OP_MODE 0x01

#define REG_FRF_MSB 0x06
#define REG_FRF_MID 0x07
#define REG_FRF_LSB 0x08

#define REG_PA_CONFIG 0x09
#define REG_LNA 0x0C

#define REG_FIFO_ADDR_PTR 0x0D
#define REG_FIFO_TX_BASE_ADDR 0x0E
#define REG_FIFO_RX_BASE_ADDR 0x0F

#define REG_IRQ_FLAGS 0x12
#define REG_RX_NB_BYTES 0x13

#define REG_MODEM_CONFIG_1 0x1D
#define REG_MODEM_CONFIG_2 0x1E

#define REG_PREAMBLE_MSB 0x20
#define REG_PREAMBLE_LSB 0x21

#define REG_PAYLOAD_LENGTH 0x22

#define REG_MODEM_CONFIG_3 0x26

#define REG_SYNC_WORD 0x39
#define REG_DIO_MAPPING_1 0x40
#define REG_VERSION 0x42

// Operating modes

#define MODE_LONG_RANGE 0x80
#define MODE_LOW_FREQUENCY 0x08

#define MODE_SLEEP 0x00
#define MODE_STDBY 0x01
#define MODE_TX 0x03
// IRQ flags

#define IRQ_TX_DONE 0x08

static bool initialized = false;

// --------------------------------------------------
// SPI
// --------------------------------------------------

static void cs_select() { gpio_put(PIN_CS, 0); }

static void cs_deselect() { gpio_put(PIN_CS, 1); }

static void write_register(uint8_t reg, uint8_t value) {

  uint8_t buffer[2] = {(uint8_t)(reg | 0x80), value};

  cs_select();

  spi_write_blocking(SPI_PORT, buffer, 2);

  cs_deselect();
}

static uint8_t read_register(uint8_t reg) {

  uint8_t tx[2] = {(uint8_t)(reg & 0x7F), 0x00};

  uint8_t rx[2] = {0};

  cs_select();

  spi_write_read_blocking(SPI_PORT, tx, rx, 2);

  cs_deselect();

  return rx[1];
}

static void set_mode(uint8_t mode) {

  write_register(REG_OP_MODE, MODE_LONG_RANGE | MODE_LOW_FREQUENCY | mode);

  sleep_ms(2);
}

// --------------------------------------------------
// Reset
// --------------------------------------------------

static void reset_radio() {

  gpio_put(PIN_RESET, 0);
  sleep_ms(10);

  gpio_put(PIN_RESET, 1);
  sleep_ms(20);
}

// --------------------------------------------------
// Frequency
// --------------------------------------------------

static void set_frequency(uint32_t frequency_hz) {

  // FRF = frequency * 2^19 / 32 MHz

  uint64_t frf = ((uint64_t)frequency_hz << 19) / 32000000ULL;

  write_register(REG_FRF_MSB, (frf >> 16) & 0xFF);
  write_register(REG_FRF_MID, (frf >> 8) & 0xFF);
  write_register(REG_FRF_LSB, frf & 0xFF);
}

// --------------------------------------------------
// Initialization
// --------------------------------------------------

int sx1278_init(void) {

  // GPIO initialization

  spi_init(SPI_PORT, SPI_BAUDRATE);

  gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
  gpio_set_function(PIN_SCK, GPIO_FUNC_SPI);
  gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);

  gpio_init(PIN_CS);
  gpio_set_dir(PIN_CS, GPIO_OUT);
  gpio_put(PIN_CS, 1);

  gpio_init(PIN_RESET);
  gpio_set_dir(PIN_RESET, GPIO_OUT);
  gpio_put(PIN_RESET, 1);

  gpio_init(PIN_DIO0);
  gpio_set_dir(PIN_DIO0, GPIO_IN);
  gpio_pull_down(PIN_DIO0);

  reset_radio();

  // Check chip version

  uint8_t version = read_register(REG_VERSION);

  if (version != 0x12) {
    initialized = false;
    return SX1278_ERROR;
  }

  // Enter LoRa sleep mode

  set_mode(MODE_SLEEP);

  // Enter standby mode

  set_mode(MODE_STDBY);

  // Frequency: 433.92 MHz

  set_frequency(433920000);

  // TX FIFO base address

  write_register(REG_FIFO_TX_BASE_ADDR, 0x00);
  write_register(REG_FIFO_RX_BASE_ADDR, 0x00);

  write_register(REG_FIFO_ADDR_PTR, 0x00);

  // PA_BOOST, 17 dBm
  // Output power = 2 + (PA_CONFIG & 0x0F)

  write_register(REG_PA_CONFIG, 0x8F);

  // LNA boost

  write_register(REG_LNA, 0x23);

  // Bandwidth 125 kHz
  // Coding rate 4/5
  // Explicit header
  // RegModemConfig1 = 0x72

  write_register(REG_MODEM_CONFIG_1, 0x72);

  // SF7
  // CRC enabled

  write_register(REG_MODEM_CONFIG_2, 0x74);

  // AGC automatic

  write_register(REG_MODEM_CONFIG_3, 0x04);

  // Preamble length: 8

  write_register(REG_PREAMBLE_MSB, 0x00);
  write_register(REG_PREAMBLE_LSB, 0x08);

  // Sync word: private LoRa network

  write_register(REG_SYNC_WORD, 0x12);

  // DIO0 mapping: TxDone

  write_register(REG_DIO_MAPPING_1, 0x00);

  // Clear pending IRQ flags

  write_register(REG_IRQ_FLAGS, 0xFF);

  set_mode(MODE_STDBY);

  initialized = true;

  return SX1278_OK;
}

// --------------------------------------------------
// Transmission
// --------------------------------------------------

int sx1278_transmit(const uint8_t *data, size_t length, uint32_t timeout_ms) {

  if (!initialized || data == NULL) {
    return SX1278_ERROR;
  }

  if (length == 0 || length > 255) {
    return SX1278_INVALID;
  }

  set_mode(MODE_STDBY);

  // Clear previous IRQ flags

  write_register(REG_IRQ_FLAGS, 0xFF);

  // Reset FIFO pointer

  write_register(REG_FIFO_ADDR_PTR, 0x00);

  // Write payload to FIFO

  for (size_t i = 0; i < length; i++) {
    write_register(REG_FIFO, data[i]);
  }

  // Set payload length

  write_register(REG_PAYLOAD_LENGTH, (uint8_t)length);

  // Enter TX mode

  gpio_put(PIN_CS, 1);

  set_mode(MODE_TX);

  absolute_time_t deadline = make_timeout_time_ms(timeout_ms);

  // Wait for TxDone

  while (true) {

    uint8_t irq = read_register(REG_IRQ_FLAGS);

    if (irq & IRQ_TX_DONE) {

      // Clear TxDone

      write_register(REG_IRQ_FLAGS, IRQ_TX_DONE);

      set_mode(MODE_STDBY);

      return SX1278_OK;
    }

    if (absolute_time_diff_us(get_absolute_time(), deadline) <= 0) {

      set_mode(MODE_STDBY);

      return SX1278_TIMEOUT;
    }

    tight_loop_contents();
  }
}

// --------------------------------------------------
// Diagnostic
// --------------------------------------------------

uint8_t sx1278_get_version(void) { return read_register(REG_VERSION); }
