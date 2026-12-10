/* Hardware Configuration */
#ifndef HARDWARE_CONFIG__H
#define HARDWARE_CONFIG__H

#define PIN_LED 25

/* UART */
// By default the stdout UART is `uart0`, so we will use the second one
#define UART_ID uart0
#define BAUD_RATE 115200

#define UART_TX_PIN 0
#define UART_RX_PIN 1

/* I2C*/
#define I2C_PORT i2c1
#define I2C_SDA 26
#define I2C_SCL 27
#define I2C_BAUDRATE 400000

/* SPI */
#define SPI_PORT spi0
#define PIN_MISO 20
#define PIN_SCK  18
#define PIN_MOSI 19
#define SPI_PORT_MICRO_SD spi1

// microsd
// chip select bad name no reason to fix
#define PIN_CS 16
#define MICROSD_DRIVE "0:"
#define DATA_DIRECTORY "data"
#define FILE_NAME_FORMAT "0:/data/data_%04lu.csv"

//#define SPI_BAUDRATE (12500 * 1000)
#define SPI_BAUDRATE (1000 * 1000)
/* RADIO */
#define PIN_RADIO_CS 17
#define PIN_RADIO_DIO0 21
#define PIN_RADIO_RESET 22


/* GPS */

#define GPS_UART uart1
#define GPS_UART_IRQ UART1_IRQ
#define GPS_TX 8
#define GPS_RX 9
#define GPS_BAUD 9600
#define GPS_RX_BUFFER_SIZE 2048

/* HMC */
#define HMC_GAIN_SETTINGS range_4 

#endif // HARDWARE_CONFIG__H