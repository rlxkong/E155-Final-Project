// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// game_end.c
// 12/6/2026
// Purpose: Win / lose / restart logic.
//          The MCU only decides the mode; it reaches the FPGA in every game-state packet
//          (flags byte, bits 1:0), and vga_game_end.sv draws the message:
//            MODE_WON  (1) -> "YOU WIN"  in green
//            MODE_LOST (2) -> "YOU LOSE" in red

#include <stdio.h>          // DEBUG: printf -> SEGGER Debug Terminal
#include "game_end.h"
#include "walls.h"          // dotAtGoal
#include "maze.h"           // maze_levels, NUM_LEVELS
#include "fpga.h"           // fpga_load_maze
#include "countdown.h"      // countdownStart / countdownStop / countdownTake (TIM7)

#define GAME_END_DEBUG 1    // 1 = print a line when the game is won, lost or restarted

void gameLoadLevel(GameStatus *game, uint8_t level) {
    if (level >= NUM_LEVELS) level = 0;
    game->level = level;
    wallsSetMaze(maze_levels[level]);       // collisions
    fpga_load_maze(maze_levels[level]);     // picture (~10 ms at the current SPI speed)
#if GAME_END_DEBUG
    printf("level %u of %u\n", level + 1, NUM_LEVELS);
#endif
}

void gameStart(GameStatus *game, PlayerState *player) {
    joystickInitState(player);          // dot back to the start tile
    game->seconds_left = GAME_TIME_S;   // timer back to 2:00
    game->mode         = MODE_PLAYING;
    game->hold_ticks   = 0;
    countdownStart();                   // restart TIM7 so the first second is a full second
#if GAME_END_DEBUG
    printf("new round: %u:%02u\n", game->seconds_left / 60, game->seconds_left % 60);
#endif
}

void gameUpdate(GameStatus *game, PlayerState *player, uint8_t button_is_down) {
    // A "press" is only the tick the button goes down, so holding it counts once
    uint8_t button_pressed = button_is_down && !game->button_was_down;
    game->button_was_down  = button_is_down;

    // Holding either button for 5 s restarts at any time (even mid-round)
    game->hold_ticks = button_is_down ? game->hold_ticks + 1 : 0;
    if (game->hold_ticks == HOLD_RESTART_TICKS) {
        gameLoadLevel(game, 0);
        gameStart(game, player);
        return;
    }

    if (game->mode == MODE_PLAYING) {
        // Read both sticks and move the dot (walls stop it)
        joystickUpdate(player, 1);

        // Win: any part of the dot touches the yellow goal tile.
        // Checked before the timer, so reaching the goal on the last tick still wins.
        if (dotAtGoal(player)) {
            game->mode = MODE_WON;
            countdownStop();            // freeze the clock on the win screen
#if GAME_END_DEBUG
            printf("YOU WIN with %u:%02u left\n", game->seconds_left / 60, game->seconds_left % 60);
#endif
        }
        // Lose: TIM7 says a second passed and that was the last one
        else if (countdownTake() && game->seconds_left > 0) {
            game->seconds_left--;
            if (game->seconds_left == 0) {
                game->mode = MODE_LOST;
                countdownStop();
#if GAME_END_DEBUG
                printf("YOU LOSE (time ran out)\n");
#endif
            }
        }
    }
    // WON: a button tap moves on to the next level (wraps to level 1 after the last one)
    else if (game->mode == MODE_WON && button_pressed) {
        gameLoadLevel(game, game->level + 1);
        gameStart(game, player);
    }
    // LOST: a button tap retries the same level
    // (buttons are ignored while playing, so a bump mid-game does nothing)
    else if (game->mode == MODE_LOST && button_pressed) {
        gameStart(game, player);
    }
}