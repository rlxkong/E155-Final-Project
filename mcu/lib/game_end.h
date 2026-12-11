// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// game_end.h
// 12/6/2026
// Purpose: Win / lose / restart logic. The MCU decides when the game ends and sends the
//          mode to the FPGA every tick; the FPGA draws "YOU WIN" or "YOU LOSE" (vga_game_end.sv).

#ifndef GAME_END_H
#define GAME_END_H

#include <stdint.h>
#include "joystick.h"   // PlayerState

// Game modes, sent to the FPGA in the low 2 bits of the flags byte
#define MODE_PLAYING        0
#define MODE_WON            1   // dot touched the yellow goal -> FPGA shows "YOU WIN"
#define MODE_LOST           2   // timer reached 0:00          -> FPGA shows "YOU LOSE"

#define GAME_TIME_S         120 // 2:00 countdown
#define HOLD_RESTART_TICKS  300 // hold a joystick button 5 s (300 ticks at 60 Hz) to restart any time

// Everything the game needs to remember between ticks
typedef struct {
    uint8_t  mode;              // MODE_PLAYING, MODE_WON or MODE_LOST
    uint8_t  level;             // 0 = first level
    uint16_t seconds_left;      // countdown
    uint8_t  button_was_down;   // a button was held on the last tick (to catch new presses)
    uint16_t hold_ticks;        // how many ticks a button has been held
} GameStatus;

// Switch to a level: collisions use its maze and the FPGA gets the same 150 bytes
// Call once at startup (level 0) before gameStart()
void gameLoadLevel(GameStatus *game, uint8_t level);

// Start a new round: dot to the start tile, timer to 2:00, mode PLAYING, TIM7 restarted.
// Call once after countdownInit(), and it is also used for every restart.
void gameStart(GameStatus *game, PlayerState *player);

// Call once per 60 Hz tick with whether either joystick button is down (button_down()).
//   PLAYING: move the dot; touching the goal -> WON, timer hits 0:00 -> LOST (clock freezes)
//   WON / LOST: dot and timer stay frozen; a button tap starts a new round
//   Any time: holding a button for 5 s starts a new round
void gameUpdate(GameStatus *game, PlayerState *player, uint8_t button_is_down);

#endif // GAME_END_H