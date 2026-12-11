/*
File: main.c
Author: Rebecca Kong and Emily Ing
Email: rkong@hmc.edu and eing@hmc.edu
Date: 11/16/26
*/


#include "main.h"
#include "adc.h"
#include "joystick.h"
#include "tick.h"
#include "countdown.h"
#include "game_end.h"
#include "spi.h"
#include "fpga.h"
#include "buttons.h"
#include "maze.h"

int main(void) {
    // set SystemCoreClock to CPU speed (4 MHz)
    printf("main started\n");          // 1. if this doesn't show, step 2's setting is the problem
    SystemCoreClockUpdate();

    // intialize SPI, ADC, and GPIO
    spi1_init();
    adcInit();
    joystickCalibrate();            // read each stick's resting position (hands off!)
    printf("adc ready\n");             // 2. if missing, it's stuck inside adcInit()
    buttons_init();

    PlayerState player;
    GameStatus game = {0};          // mode, time left, lives, menu state (game_end.c)

    countdownInit();                // TIM7, stopped (restart)
    tickInit();                     // TIM6, 60 Hz
    printf("timers started\n");

    gameLoadLevel(&game, 0);      // dot to start, timer to 2:00, countdown running
    printf("maze sent\n");             // 3. if missing, it's stuck in SPI
    gameEnterMenu(&game, &player);

    while (1) {
        while(!tickTake());         // wait for the 60Hz tick
        

        // menu, move the dot, check win/lose, handle restarts
        gameUpdate(&game, &player, button_down());

        // every tick send the dot position, time, level, lives, and mode to FPGA
        fpga_send_game_state(gameDotX(&game, &player), (uint16_t)player.dot_y, game.seconds_left, game.level + 1, gameLivesField(&game), game.mode);
  }
}
