// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// walls.h
// 12/1/2026
// Purpose: Wall collision and goal detection against the 40x30 maze table in flash

#ifndef WALLS_H
#define WALLS_H

#include <stdint.h>
#include "joystick.h"   // PlayerState, DOT_SIZE
#include "maze.h"       // maze_level1: the same table that is sent to the FPGA

// Maze geometry: 640x480 split into 16x16 px tiles, where the maze is 39 tiles seperated by 8 px
// dividing a pixel by 16 tells you which tile its on
#define TILE_SHIFT          4                       // tile = pixel >> 4 (divide by 16)
#define TILE_SIZE           (1 << TILE_SHIFT)       // 16 px
#define MAZE_COLS           39                      // 640 / 16 with 8 px borders
#define MAZE_ROWS           30                      // 480 / 16
#define MAZE_BYTES_PER_ROW  5         // 5 bytes = 40 bits per row
#define MAZE_X_OFFSET       8                       // screen x of the maze's left edge: (640 - 624) / 2
#define HUD_ROWS            3                       // rows 0-2 (top 48 px) are the HUD strip (timer etc.), never part of the maze

// Start and goal tiles (both are open corridor in maze_level1)
// start in top left, gap in right border is goal
#define START_COL   1
#define START_ROW   4       // 3 rows of HUD
#define GOAL_COL    38      // the gap in the right border wall
#define GOAL_ROW    28      // last maze row above bottom border

// Use this maze table for all wall checks
void wallsSetMaze(const uint8_t *maze);

// 1 if tile (col, row) is a wall. Anything off the 40x30 grid counts as wall.
uint8_t isWallTile(int col, int row);

// 1 if a DOT_SIZE x DOT_SIZE dot with top-left corner (px, py) overlaps any wall tile
uint8_t dotHitsWall(int px, int py);

// Move the dot along one axis by v pixels, stopping flush against a wall.
// Returns 1 if a wall stopped it (used for losing lives).
uint8_t moveDotX(PlayerState *state, int16_t v);
uint8_t moveDotY(PlayerState *state, int16_t v);

// 1 if any part of the dot is on the goal tile
uint8_t dotAtGoal(const PlayerState *state);

#endif // WALLS_H