// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// spi_test.h
// 12/3/2026
// Purpose: Bring-up tests for the MCU -> FPGA SPI link

#ifndef SPI_TEST_H
#define SPI_TEST_H

// Test 1 (MCU only): checks that SPI1 itself works.
// Needs a jumper wire from D11 (COPI/MOSI) to D12 (CIPO/MISO), and the FPGA's
// wire unplugged from D12. Every byte sent should come straight back.
void spiLoopbackTest(void);

// Test 2 (MCU + FPGA): sends a known pattern to the FPGA forever, no joysticks needed.
//   - dot sweeps left to right along the top corridor (y = 20), then jumps back
//   - timer counts down from 9:59, one second per second
//   - mode changes every 5 seconds: PLAYING -> WON -> LOST -> PLAYING ...
// Prints what it sends once a second. Never returns.
void spiPatternTest(void);

#endif // SPI_TEST_H