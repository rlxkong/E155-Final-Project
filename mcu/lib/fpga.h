// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// fpga.h
// 12/7/2026
// Purpose: MCU -> FPGA packets over SPI1.
//   Command 0x01 + 150 bytes : load the maze into FPGA block RAM (startup and level changes)
//   Command 0x02 + 6 bytes   : game state, sent every 60 Hz tick
//       byte 1    {level[2:0], 000, dot_x[9:8]}      level 1-5, shown as "L n" in the HUD
//       byte 2    dot_x[7:0]
//       bytes 3-4 dot Y (MSB first)
//       byte 5    {sec_tens[3:0], sec_ones[3:0]}
//       byte 6    {lives[2:0], 0, min[1:0], mode[1:0]}   lives 7 = casual (infinity sign)

#ifndef FPGA_H
#define FPGA_H

#include <stdint.h>

// Send the 150-byte maze table (same table walls.c uses for collisions)
void fpga_load_maze(const uint8_t *maze);

// Send the dot position, time left (s), level number (1-5), lives (0-6, 7 = casual) and mode
void fpga_send_game_state(uint16_t dot_x, uint16_t dot_y, uint16_t seconds_left,
                          uint8_t level_num, uint8_t lives, uint8_t mode);

#endif // FPGA_H