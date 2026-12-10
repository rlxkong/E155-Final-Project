/*
File: maze.h
Summary: Maze tables (40x30 tiles, 16 px each), stored in flash.
         The MCU uses the current level for collisions AND sends the same bytes
         to the FPGA, so the picture and the physics can never disagree.
         To add a level: add a 150-byte table in maze.c, add it to maze_levels[],
         and bump NUM_LEVELS.
*/
#ifndef MAZE_H
#define MAZE_H
#include <stdint.h>

#define NUM_LEVELS 5

extern const uint8_t maze_level1[150];
extern const uint8_t maze_level2[150];
extern const uint8_t maze_level3[150];
extern const uint8_t maze_level4[150];
extern const uint8_t maze_level5[150];

// All levels in play order
extern const uint8_t *const maze_levels[NUM_LEVELS];

#endif