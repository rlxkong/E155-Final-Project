// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// fpga.c
// 12/7/2026
// Purpose: Builds the MCU -> FPGA packets and sends them with the SPI driver.

#include "fpga.h"
#include "spi.h"

#define CMD_LOAD_MAZE   0x01
#define CMD_GAME_STATE  0x02
#define MAZE_BYTES      150

// seconds -> {min, sec_tens, sec_ones}, the format vga_countdown.sv takes
static uint16_t toBCD(uint16_t secs) {
    uint16_t min = secs / 60, sec = secs % 60;
    // packing minutes:seconds time into a 16-bit value
    // min is bits 15-8, bits 7-4 is tens digit of seconds, bits 3-0 is the ones digit of seconds
    // ex: 2:37 gives min = 2 and sec = 37, so result is 0x0237
    return (uint16_t)((min << 8) | ((sec / 10) << 4) | (sec % 10));
}

void fpga_load_maze(const uint8_t *maze) {
    spi1_cs_low(); // spi low initializing
    spi1_transfer(CMD_LOAD_MAZE);
    for (int i = 0; i < MAZE_BYTES; i++) {
        spi1_transfer(maze[i]);         // 150 bytes = 1,200 bits
    }
    spi1_cs_high();
}

void fpga_send_game_state(uint16_t dot_x, uint16_t dot_y, uint16_t seconds_left, uint8_t mode) {
    uint16_t bcd       = toBCD(seconds_left);
    uint8_t  time_byte = (uint8_t)(bcd & 0xFF); // sec_tens, sec_ones. keeps the low 8 bits
    //shifting minutes down into the low byte; keeping only 4 bits of mins; shifting mins 4 bits left; keeping values 0-3 for mode
    uint8_t  flags     = (uint8_t)((((bcd >> 8) & 0x0F) << 4) | (mode & 0x03));  // min, mode. 

    spi1_cs_low();
    spi1_transfer(CMD_GAME_STATE);
    spi1_transfer((dot_x >> 8) & 0xFF); // Byte 1: dot X MSB
    spi1_transfer(dot_x & 0xFF);        // Byte 2: dot X LSB
    spi1_transfer((dot_y >> 8) & 0xFF); // Byte 3: dot Y MSB
    spi1_transfer(dot_y & 0xFF);        // Byte 4: dot Y LSB
    spi1_transfer(time_byte);           // Byte 5: seconds (BCD)
    spi1_transfer(flags);               // Byte 6: minutes + mode
    spi1_cs_high();
}