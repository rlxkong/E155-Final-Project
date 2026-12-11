// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// game_end.c
// 12/6/2026
// Purpose: Menu / play / win / lose logic, lives, and level select.
//          The MCU only decides the mode; it reaches the FPGA in every game-state packet
//          (flags byte, bits 1:0), and the FPGA draws:
//            MODE_WON  (1) -> "YOU WIN"  in green          (vga_game_end.sv)
//            MODE_LOST (2) -> "YOU LOSE" in red            (vga_game_end.sv)
//            heart x lives (or infinity) and "L n" in the HUD (vga_lives.sv)
//          Changing level resends the maze with command 0x01; the FPGA accepts that any time.

#include <stdio.h>          // DEBUG: printf -> SEGGER Debug Terminal
#include "game_end.h"
#include "walls.h"          // dotAtGoal, wallsSetMaze
#include "maze.h"           // maze_levels, NUM_LEVELS
#include "fpga.h"           // fpga_load_maze
#include "countdown.h"      // countdownStart / countdownStop / countdownTake (TIM7)

#define GAME_END_DEBUG 1    // 1 = print a line on every menu choice, start, win, loss and life lost

// Normal (lives) mode gets more time than casual mode
static uint16_t roundTime(const GameStatus *game) {
    return game->casual ? GAME_TIME_S : GAME_TIME_LIVES_S;
}

void gameLoadLevel(GameStatus *game, uint8_t level) {
    if (level >= NUM_LEVELS) level = 0;
    game->level = level;
    wallsSetMaze(maze_levels[level]);       // collisions
    fpga_load_maze(maze_levels[level]);     // picture (~10 ms at the current SPI speed)
#if GAME_END_DEBUG
    printf("level %u of %u\n", level + 1, NUM_LEVELS);
#endif
}

void gameEnterMenu(GameStatus *game, PlayerState *player) {
    joystickInitState(player);          // dot waits on the start tile
    countdownStop();
    game->seconds_left = roundTime(game);   // HUD shows the time this mode starts with
    game->mode         = MODE_MENU;
    game->hold_ticks   = 0;
    game->lives        = LIVES_START;   // HUD shows the lives the round will start with
    game->p1_armed     = 0;             // sticks must come back to the middle before the first push
    game->p2_armed     = 0;
    game->blink_ticks  = 0;
    game->dot_hidden   = 0;
#if GAME_END_DEBUG
    printf("menu: level %u, %s\n", game->level + 1, game->casual ? "casual" : "normal");
#endif
}

void gameStart(GameStatus *game, PlayerState *player) {
    joystickInitState(player);          // dot back to the start tile
    game->seconds_left  = roundTime(game);  // 3:00 normal, 2:00 casual
    game->mode          = MODE_PLAYING;
    game->hold_ticks    = 0;
    game->lives         = LIVES_START;  // full lives every round
    game->grace_ticks   = 0;
    game->touching_wall = 0;
    game->dot_hidden    = 0;
    countdownStart();                   // restart TIM7 so the first second is a full second
#if GAME_END_DEBUG
    printf("start: level %u, %s\n", game->level + 1, game->casual ? "casual" : "normal");
#endif
}

// Menu: one level / mode change per push. The stick has to come back to the middle
// before the next push counts, so holding it doesn't spin through the levels.
static void menuUpdate(GameStatus *game) {
    int8_t p1_dir, p2_dir;
    joystickReadDirections(&p1_dir, &p2_dir);

    if (p1_dir == 0) {
        game->p1_armed = 1;
    } else if (game->p1_armed) {
        game->p1_armed = 0;
        uint8_t next = (p1_dir > 0) ? (uint8_t)((game->level + 1) % NUM_LEVELS)
                                    : (uint8_t)((game->level + NUM_LEVELS - 1) % NUM_LEVELS);
        gameLoadLevel(game, next);      // the new maze shows behind the dot right away
    }

    if (p2_dir == 0) {
        game->p2_armed = 1;
    } else if (game->p2_armed) {
        game->p2_armed = 0;
        game->casual = !game->casual;   // either direction flips normal <-> casual
        game->seconds_left = roundTime(game);   // HUD timer switches 3:00 <-> 2:00 with it
#if GAME_END_DEBUG
        printf("mode: %s\n", game->casual ? "casual" : "normal");
#endif
    }

    // Blink the dot so it's clear the game is waiting for a button
    if (++game->blink_ticks >= BLINK_TICKS) {
        game->blink_ticks = 0;
        game->dot_hidden  = !game->dot_hidden;
    }
}

void gameUpdate(GameStatus *game, PlayerState *player, uint8_t button_is_down) {
    // A "press" is only the tick the button goes down, so holding it counts once
    uint8_t button_pressed = button_is_down && !game->button_was_down;
    game->button_was_down  = button_is_down;

    // Holding either button for 5 s goes back to the menu at any time (even mid-round)
    game->hold_ticks = button_is_down ? game->hold_ticks + 1 : 0;
    if (game->hold_ticks == HOLD_RESTART_TICKS) {
        gameEnterMenu(game, player);
        return;
    }

    if (game->mode == MODE_MENU) {
        if (button_pressed) gameStart(game, player);
        else                menuUpdate(game);
    }
    else if (game->mode == MODE_PLAYING) {
        // Read both sticks and move the dot (walls stop it)
        uint8_t hit = joystickUpdate(player, 1);

        // Lives: only a NEW touch counts (pressing against a wall costs one life, not one per tick),
        // and hits are ignored for GRACE_TICKS after losing a life
        uint8_t new_hit = hit && !game->touching_wall;
        game->touching_wall = hit;
        if (game->grace_ticks > 0) game->grace_ticks--;

        if (!game->casual && new_hit && game->grace_ticks == 0) {
            game->lives--;
            game->grace_ticks = GRACE_TICKS;
#if GAME_END_DEBUG
            printf("wall hit: %u lives left\n", game->lives);
#endif
            if (game->lives == 0) {
                game->mode = MODE_LOST;
                countdownStop();
#if GAME_END_DEBUG
                printf("YOU LOSE (out of lives)\n");
#endif
                return;
            }
        }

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
    // WON: a button tap goes to the menu with the next level picked
    else if (game->mode == MODE_WON && button_pressed) {
        gameLoadLevel(game, game->level + 1);
        gameEnterMenu(game, player);
    }
    // LOST: a button tap goes to the menu with the same level picked
    // (buttons are ignored while playing, so a bump mid-game does nothing)
    else if (game->mode == MODE_LOST && button_pressed) {
        gameEnterMenu(game, player);
    }
}

uint16_t gameDotX(const GameStatus *game, const PlayerState *player) {
    if (game->mode == MODE_MENU && game->dot_hidden) return DOT_HIDDEN_X;
    return (uint16_t)player->dot_x;
}

uint8_t gameLivesField(const GameStatus *game) {
    return game->casual ? LIVES_CASUAL : game->lives;
}