// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// spi.h
// 12/7/2026
// Purpose: SPI1 driver (MCU = controller). Mode 0, 8-bit, MSB first.
//          Pins: SCK = PB3, CIPO = PB4, COPI = PB5, CS = PA4 (driven by software).

#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <stm32l432xx.h>

// pin definitions
#define SPI_AF        5                     // AF5 = SPI1

#define SCK_PIN       3     // PB3, Nucleo D13 -> FPGA SCK
#define SDO_PIN       4     // PB4, Nucleo D12 <- FPGA SDO (CIPO)
#define SDI_PIN       5     // PB5, Nucleo D11 -> FPGA SDI (COPI)

#define CS_PIN        4     // PA4, Nucleo A3  -> FPGA CS

// Configure SPI1 and the CS pin (CS idles high)
void spi1_init(void);

// Send one byte and return the byte received at the same time
uint8_t spi1_transfer(uint8_t data);

// Drive CS low to start a transaction
void spi1_cs_low(void);

// Wait for the last bit to finish shifting, then drive CS high
void spi1_cs_high(void);

#endif // SPI_H