/**
    Main Header: Contains general defines and selected portions of CMSIS files
    @file main.h
    @author Rebecca Kong, Emily Ing
    @version 1.0 11/8/2026
*/

#ifndef MAIN_H
#define MAIN_H

#include "STM32L432KC.h"

#define BUFF_LEN 32

#define GAME_TIME_S  120     // 2:00 countdown
#define MODE_PLAYING 0
#define MODE_WON     1
#define MODE_LOST    2

#endif // MAIN_H