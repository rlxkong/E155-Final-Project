// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// walls.c
// 12/1/2026
// Purpose: Wall collision and goal detection against the 40x30 maze table in flash
//
// Maze format: 5 bytes per row, MSB = leftmost tile, 1 = wall.
//   Tile (col, row) lives in byte  row*5 + col/8,  bit  7 - col%8.
//
// Why the dot can never tunnel through a wall: it moves at most 4 px per tick,
// and moveDotX/moveDotY check every single pixel step along the way, so even a
// wall 1 px thick would stop it. (Our walls are 16 px thick anyway.)

#include "walls.h"

// The level being played. game_end.c switches it with wallsSetMaze()
static const uint8_t *current_maze = maze_level1;

void wallsSetMaze(const uint8_t *maze) {
    current_maze = maze;
}

// keeps the dot within the borders of the screen
uint8_t isWallTile(int col, int row) {
    // Off the grid = wall, so the dot can't leave the screen (replaces the old clamp)
    if (col < 0 || col >= MAZE_COLS || row < 0 || row >= MAZE_ROWS) return 1;

    // HUD strip never playable
    if (row < HUD_ROWS) return 1;

    // finds the byte that we are checking wall logic for
    // 5 bytes per a row and 8 bits per a byte
    uint8_t byte = current_maze[row * MAZE_BYTES_PER_ROW + (col >> 3)]; // col >> 3 = col / 8
    // find the corresponding bit within the byte
    // bits arranged with MSB so bit 7 is the leftmost, therefore position is 7 - col%8
    // only return the last bit after shifting
    return (byte >> (7 - (col % 8))) & 1;
}

// finds where the dot hits the wall
uint8_t dotHitsWall(int px, int py) {
    // default where neg position always counts as hitting a wall and anything pass maze offset is a wall
    if (px < MAZE_X_OFFSET || py < 0) return 1;

    // x measured from maze's edge (with 8px offset)
    int mx = px - MAZE_X_OFFSET;

    // Tiles under the dot's left/right columns and top/bottom rows.
    // An 8 px dot on a 16 px grid touches at most 2x2 = 4 tiles.
    int c0 = mx >> TILE_SHIFT;                      // tile under the dot's left edge
    int c1 = (mx + DOT_SIZE - 1) >> TILE_SHIFT;     // tile under the right edge
    int r0 = py >> TILE_SHIFT;                      // tile under the top edge
    int r1 = (py + DOT_SIZE - 1) >> TILE_SHIFT;     // tile under the bottom edge

    // check every tile in 8x8 px range the dot covers
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (isWallTile(c, r)) return 1;
        }
    }
    return 0;
}

// Step one pixel at a time toward the target; stop on the last pixel that was clear.
// That leaves the dot touching the wall instead of stopping up to 3 px short of it.
// handles hitting the wall in the x-axis
// returns 1 if a wall stopped the dot this tick (used for losing lives)
uint8_t moveDotX(PlayerState *state, int16_t v) {
    // sets direction if pos go right, if neg go left
    int16_t step = (v > 0) ? 1 : -1;
    for (int16_t i = 0; i != v; i += step) {
        // checks next pixel where if it is a wall the dot stops
        if (dotHitsWall(state->dot_x + step, state->dot_y)) return 1;
        state->dot_x += step;
    }
    return 0;
}

// handles hitting the wall in the y-axis
// returns 1 if a wall stopped the dot this tick (used for losing lives)
uint8_t moveDotY(PlayerState *state, int16_t v) {
    int16_t step = (v > 0) ? 1 : -1;
    for (int16_t i = 0; i != v; i += step) {
        if (dotHitsWall(state->dot_x, state->dot_y + step)) return 1;
        state->dot_y += step;
    }
    return 0;
}

// checks if dot reached goal
uint8_t dotAtGoal(const PlayerState *state) {
    // x measured from maze's edge (with 8px offset)
    int mx = state->dot_x - MAZE_X_OFFSET;

    // checks which tiles the dot covers and checks if the goal tile is one of them
    // is true if any pixel touches the goal
    int c0 = mx >> TILE_SHIFT;
    int c1 = (mx + DOT_SIZE - 1) >> TILE_SHIFT;
    int r0 = state->dot_y >> TILE_SHIFT;
    int r1 = (state->dot_y + DOT_SIZE - 1) >> TILE_SHIFT;
    return (GOAL_COL >= c0 && GOAL_COL <= c1 && GOAL_ROW >= r0 && GOAL_ROW <= r1);
}