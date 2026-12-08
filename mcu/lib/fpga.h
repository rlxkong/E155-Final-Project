// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// fpga.h
// 12/7/2026
// Purpose: MCU -> FPGA packets over SPI1.
//   Command 0x01 + 150 bytes : load the maze into FPGA block RAM (once at startup)
//   Command 0x02 + 6 bytes   : game state, sent every 60 Hz tick
//       bytes 1-2 dot X, bytes 3-4 dot Y (MSB first)
//       byte 5    {sec_tens[3:0], sec_ones[3:0]}
//       byte 6    {min[3:0], 00, mode[1:0]}

#ifndef FPGA_H
#define FPGA_H

#include <stdint.h>

// Send the 150-byte maze table (same table walls.c uses for collisions)
void fpga_load_maze(const uint8_t *maze);

// Send the dot position, time left (in seconds) and game mode
void fpga_send_game_state(uint16_t dot_x, uint16_t dot_y, uint16_t seconds_left, uint8_t mode);

#endif // FPGA_H