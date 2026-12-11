// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// spi_test.c
// 12/3/2026
// Purpose: Bring-up tests for the MCU -> FPGA SPI link.
//          Uses the SPI functions that live in main.c.

#include <stdio.h>
#include <stdint.h>
#include "spi_test.h"
#include "tick.h"

// Game modes (same numbers as main.h)
#define MODE_PLAYING 0
#define MODE_WON     1
#define MODE_LOST    2

// These are defined in main.c
uint8_t spi1_transfer(uint8_t data);
void    fpga_send_game_state(uint16_t dot_x, uint16_t dot_y, uint16_t timer_bcd, uint8_t mode);

// seconds -> {min, sec_tens, sec_ones}, same as toBCD() in main.c
static uint16_t secondsToBCD(uint16_t secs) {
    uint16_t min = secs / 60, sec = secs % 60;
    return (uint16_t)((min << 8) | ((sec / 10) << 4) | (sec % 10));
}

void spiLoopbackTest(void) {
    // With D11 wired to D12, whatever goes out on COPI comes back on CIPO,
    // so spi1_transfer() should return exactly the byte it sent.
    // These patterns catch stuck-low, stuck-high and swapped-bit problems.
    const uint8_t patterns[] = { 0x00, 0xFF, 0x55, 0xAA, 0x01, 0x80, 0x3C };
    int fails = 0;

    printf("\n--- SPI loopback test (D11 jumpered to D12) ---\n");
    for (unsigned i = 0; i < sizeof patterns; i++) {
        uint8_t got = spi1_transfer(patterns[i]);
        printf("sent %02X  got %02X  %s\n", patterns[i], got, (got == patterns[i]) ? "ok" : "FAIL");
        if (got != patterns[i]) fails++;
    }
    printf(fails ? "LOOPBACK FAILED: %d of 7 wrong\n" : "LOOPBACK PASSED\n", fails);
    //   all 00 -> CIPO not connected to COPI (jumper missing, or FPGA still driving D12 low)
    //   all FF -> CIPO floating high
    //   wrong bits -> check SPI mode / pin setup in spi1_init()
}

void spiPatternTest(void) {
    tickInit();                                     // 60 Hz pacing, same as the game

    uint16_t x = 20;                                // dot top-left pixel
    uint16_t seconds = 599;                         // 9:59
    uint8_t  mode = MODE_PLAYING;
    uint32_t ticks = 0;

    printf("\n--- SPI pattern test: watch the monitor ---\n");
    while (1) {
        while (!tickTake());                        // once per 60 Hz tick
        ticks++;

        x += 2;                                     // 2 px per tick = 120 px/s
        if (x > 632) x = 0;                         // 640 - 8: wrap at the right edge

        if (ticks % 60 == 0) {                      // once a second
            if (seconds > 0) seconds--;
            if (ticks % 300 == 0) {                 // every 5 seconds: next mode
                mode = (mode == MODE_PLAYING) ? MODE_WON
                     : (mode == MODE_WON)     ? MODE_LOST
                                              : MODE_PLAYING;
            }
            uint16_t bcd = secondsToBCD(seconds);
            printf("sent: dot=(%u,20) time=%u:%u%u mode=%u | bytes 02 %02X %02X 00 14 %02X %02X\n",
                   x, (bcd >> 8) & 0xF, (bcd >> 4) & 0xF, bcd & 0xF, mode,
                   (x >> 8) & 0xFF, x & 0xFF, bcd & 0xFF, (((bcd >> 8) & 0xF) << 4) | mode);
        }

        fpga_send_game_state(x, 20, secondsToBCD(seconds), mode);
    }
}