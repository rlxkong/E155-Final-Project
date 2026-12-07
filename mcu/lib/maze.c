/*
File: maze.c	File: maze.c
Summary: Original test maze. 5 bytes per row, MSB = left tile, 1 = wall.	Summary: Level 1 maze. Rows of 40 tiles (5 bytes, MSB = left tile, 1 = wall); 16 px tiles.
         Start = tile (1,1). Goal = tile (39,28), the gap in the right wall (row 28 ends in 0xF4).	         Rows 0-2 are the HUD strip (all 0: the maze draws nothing there).
         Rows 3-29 are the maze: 39 tiles wide (columns 0-38; column 39 is unused padding).
         The FPGA draws it 8 px in from the left edge (MAZE_X_OFFSET), so it is centered
         with an 8 px margin on each side and single-thick walls everywhere.
         "Perfect" maze: every corridor is reachable and there is exactly one route
         (214 tiles, 72 turns), with 39 dead ends.
         Start = tile (1,4). Goal = tile (38,28), the gap in the right border.
*/
	
/*
File: maze.c
Summary: Level 1 maze. Rows of 40 tiles (5 bytes, MSB = left tile, 1 = wall); 16 px tiles.
         Rows 0-2 are the HUD strip (all 0: the maze draws nothing there).
         Rows 3-29 are the maze: 39 tiles wide (columns 0-38; column 39 is unused padding).
         The FPGA draws it 8 px in from the left edge (MAZE_X_OFFSET), so it is centered
         with an 8 px margin on each side and single-thick walls everywhere.
         "Perfect" maze: every corridor is reachable and there is exactly one route
         (214 tiles, 72 turns), with 39 dead ends.
         Start = tile (1,4). Goal = tile (38,28), the gap in the right border.
*/
#include "maze.h"

const uint8_t maze_level1[150] = {
    0x00, 0x00, 0x00, 0x00, 0x00,  // Row  0 (HUD strip: timer is drawn here)
    0x00, 0x00, 0x00, 0x00, 0x00,  // Row  1 (HUD)
    0x00, 0x00, 0x00, 0x00, 0x00,  // Row  2 (HUD)
    0xFF, 0xFF, 0xFF, 0xFF, 0xFE,  // Row  3 (top border)
    0x82, 0x02, 0x20, 0x82, 0x02,  // Row  4 (start tile (1,4))
    0xAE, 0xBA, 0xAE, 0xEA, 0xBA,  // Row  5
    0xA0, 0x88, 0xA2, 0x0A, 0x8A,  // Row  6
    0xBF, 0xEF, 0xBB, 0xFE, 0xEE,  // Row  7
    0x82, 0x20, 0x88, 0x80, 0xA2,  // Row  8
    0xEA, 0xBA, 0xEE, 0xBF, 0xBA,  // Row  9
    0x8A, 0x8A, 0x28, 0x88, 0x8A,  // Row 10
    0xBE, 0xAB, 0xEA, 0xEA, 0xAA,  // Row 11
    0x88, 0xA2, 0x22, 0x2A, 0x22,  // Row 12
    0xAE, 0xEE, 0xAB, 0xEB, 0xBE,  // Row 13
    0xAA, 0x28, 0x8A, 0x0A, 0x22,  // Row 14
    0xAA, 0xBB, 0xBE, 0xFA, 0xFA,  // Row 15
    0xA2, 0x8A, 0xA2, 0x82, 0x02,  // Row 16
    0xFB, 0xBE, 0xEA, 0xEF, 0xFA,  // Row 17
    0x80, 0x8A, 0x2A, 0x28, 0x0A,  // Row 18
    0xAE, 0xBA, 0xAB, 0xAB, 0xAA,  // Row 19
    0xA2, 0xA0, 0xAA, 0x20, 0xAA,  // Row 20
    0xBE, 0xAF, 0xAA, 0xBF, 0xAE,  // Row 21
    0x88, 0x88, 0x8A, 0x8A, 0x22,  // Row 22
    0xBB, 0xFB, 0xFA, 0xEA, 0xFA,  // Row 23
    0xA2, 0x02, 0x0A, 0x8A, 0xA2,  // Row 24
    0xEE, 0xBE, 0xFB, 0xBA, 0xBE,  // Row 25
    0x80, 0x8A, 0x22, 0x20, 0x8A,  // Row 26
    0xBF, 0xFA, 0xAA, 0xEF, 0xAA,  // Row 27
    0x80, 0x08, 0x88, 0x80, 0x20,  // Row 28 (goal gap at col 38)
    0xFF, 0xFF, 0xFF, 0xFF, 0xFE   // Row 29 (bottom border)
};