/*
File: main.c
Author: Rebecca Kong and Emily Ing
Email: rkong@hmc.edu and eing@hmc.edu
Date: 11/16/26
*/


#include "main.h"
#include "adc.h"
#include "joystick.h"
#include "maze.h"
#include "tick.h"
#include "countdown.h"
#include "game_end.h"
#include "spi.h"
#include "fpga.h"
#include "buttons.h"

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

    // Load the 150-byte maze into the FPGA's Block RAM at startup (or on restart)
    fpga_load_maze(maze_level1);
    printf("maze sent\n");             // 3. if missing, it's stuck in SPI
    //spiPatternTest();

    PlayerState player;
    GameStatus game = {0};          // mode, time left, button state (game_end.c)

    countdownInit();                // TIM7, stopped (restart)
    tickInit();                     // TIM6, 60 Hz
    printf("timers started\n");

    gameStart(&game, &player);      // dot to start, timer to 2:00, countdown running

    while (1) {
        while(!tickTake());         // wait for the 60Hz tick
        

        // move the dot, check win/lose, handle restarts
        gameUpdate(&game, &player, button_down());

        // every tick send the dot position, time, and mode to FPGA
        fpga_send_game_state((uint16_t)player.dot_x, (uint16_t)player.dot_y, toBCD(game.seconds_left), game.mode);
    }
}
