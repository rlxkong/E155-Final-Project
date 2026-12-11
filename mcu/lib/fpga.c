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
    return (uint16_t)((min << 8) | ((sec / 10) << 4) | (sec % 10));
}

void fpga_load_maze(const uint8_t *maze) {
    spi1_cs_low();
    spi1_transfer(CMD_LOAD_MAZE);
    for (int i = 0; i < MAZE_BYTES; i++) {
        spi1_transfer(maze[i]);         // 150 bytes = 1,200 bits
    }
    spi1_cs_high();
}

void fpga_send_game_state(uint16_t dot_x, uint16_t dot_y, uint16_t seconds_left,
                          uint8_t level_num, uint8_t lives, uint8_t mode) {
    uint16_t bcd       = toBCD(seconds_left);
    uint8_t  x_msb     = (uint8_t)(((level_num & 0x07) << 5) | ((dot_x >> 8) & 0x03)); // level, dot_x[9:8]
    uint8_t  time_byte = (uint8_t)(bcd & 0xFF);                                       // sec_tens, sec_ones
    // {lives[2:0], 0, min[1:0], mode[1:0]}: minutes only need 2 bits (timer is at most 2:00)
    uint8_t  flags     = (uint8_t)(((lives & 0x07) << 5) | (((bcd >> 8) & 0x03) << 2) | (mode & 0x03));

    spi1_cs_low();
    spi1_transfer(CMD_GAME_STATE);
    spi1_transfer(x_msb);               // Byte 1: level + dot X MSB
    spi1_transfer(dot_x & 0xFF);        // Byte 2: dot X LSB
    spi1_transfer((dot_y >> 8) & 0xFF); // Byte 3: dot Y MSB
    spi1_transfer(dot_y & 0xFF);        // Byte 4: dot Y LSB
    spi1_transfer(time_byte);           // Byte 5: seconds (BCD)
    spi1_transfer(flags);               // Byte 6: lives + minutes + mode
    spi1_cs_high();
}