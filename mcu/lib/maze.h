/*
File: maze.h
Summary: Maze tables (40x30 tiles, 16 px each), stored in flash.
         The MCU uses it for collision AND sends the same bytes to the FPGA,
         so the picture and the physics can never disagree.
*/
#ifndef MAZE_H
#define MAZE_H
#include <stdint.h>
extern const uint8_t maze_level1[150];
#endif