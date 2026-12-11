// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// game_end.h
// 12/6/2026
// Purpose: Menu / play / win / lose logic, lives, and level select.
//          The MCU decides the mode and sends it to the FPGA every tick;
//          the FPGA draws "YOU WIN" or "YOU LOSE" (vga_game_end.sv) and the HUD (vga_lives.sv).

#ifndef GAME_END_H
#define GAME_END_H

#include <stdint.h>
#include "joystick.h"   // PlayerState

// Game modes, sent to the FPGA in the low 2 bits of the flags byte
#define MODE_PLAYING        0
#define MODE_WON            1   // dot touched the yellow goal -> FPGA shows "YOU WIN"
#define MODE_LOST           2   // timer reached 0:00 or out of lives -> FPGA shows "YOU LOSE"
#define MODE_MENU           3   // pick level (Player 1 stick) and normal/casual (Player 2 stick)

#define GAME_TIME_S         120 // 2:00 countdown in casual mode
#define GAME_TIME_LIVES_S   480 // 4:00 countdown in normal (lives) mode. At most 239 (3:59):
                                // the packet only has 2 bits for minutes
#define HOLD_RESTART_TICKS  300 // hold a joystick button 5 s (300 ticks at 60 Hz) to go back to the menu

#define LIVES_START         5   // lives at the start of every round (normal mode)
#define LIVES_CASUAL        7   // sent to the FPGA in casual mode: it draws an infinity sign
#define GRACE_TICKS         60  // 1 s after losing a life when wall hits don't count
#define BLINK_TICKS         30  // menu: the dot blinks every 0.5 s to show the game is waiting
#define DOT_HIDDEN_X        1000 // off-screen x: vga_player draws nothing there

// Everything the game needs to remember between ticks
typedef struct {
    uint8_t  mode;              // MODE_PLAYING, MODE_WON, MODE_LOST or MODE_MENU
    uint8_t  level;             // 0 = first level
    uint16_t seconds_left;      // countdown
    uint8_t  button_was_down;   // a button was held on the last tick (to catch new presses)
    uint16_t hold_ticks;        // how many ticks a button has been held
    uint8_t  lives;             // lives left (normal mode)
    uint8_t  casual;            // 1 = casual mode: wall hits never cost a life
    uint8_t  grace_ticks;       // ticks left where wall hits don't count
    uint8_t  touching_wall;     // dot was against a wall last tick (only a NEW touch costs a life)
    uint8_t  p1_armed;          // menu: Player 1's stick was back in the middle (next push counts)
    uint8_t  p2_armed;          // menu: Player 2's stick was back in the middle
    uint8_t  blink_ticks;       // menu: counts up to BLINK_TICKS, then the dot toggles
    uint8_t  dot_hidden;        // menu: 1 = send the dot off-screen this tick
} GameStatus;

// Switch to a level: collisions use its maze and the FPGA gets the same 150 bytes.
void gameLoadLevel(GameStatus *game, uint8_t level);

// Go to the menu: dot to the start tile, timer shown at 2:00 and stopped, current level and mode kept.
// Call once at startup after gameLoadLevel(game, 0).
void gameEnterMenu(GameStatus *game, PlayerState *player);

// Start a round on the current level: dot to the start tile, timer 2:00, full lives, TIM7 restarted.
void gameStart(GameStatus *game, PlayerState *player);

// Call once per 60 Hz tick with whether either joystick button is down (button_down()).
//   MENU:    Player 1 pushes left/right -> previous/next level (shown behind the dot right away)
//            Player 2 pushes up/down    -> normal (5 lives) / casual (infinite lives)
//            a button tap -> start
//   PLAYING: move the dot; goal -> WON; timer 0:00 or 0 lives -> LOST
//            normal mode: each NEW wall hit costs a life, then 1 s of grace
//   WON:     a button tap -> menu, with the next level picked
//   LOST:    a button tap -> menu, same level picked
//   Any time: holding a button for 5 s -> menu
void gameUpdate(GameStatus *game, PlayerState *player, uint8_t button_is_down);

// What to send the FPGA: dot x (off-screen while blinking in the menu) and the lives field
uint16_t gameDotX(const GameStatus *game, const PlayerState *player);
uint8_t  gameLivesField(const GameStatus *game);

#endif // GAME_END_H