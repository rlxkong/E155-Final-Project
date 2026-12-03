/*
File: countdown.h
Summary: 1 Hz countdown timer on TIM7 (CMSIS registers + NVIC).
         The interrupt only raises a "one second passed" flag. game.c decides
         what that means, so the game logic stays hardware-free.
*/
#ifndef COUNTDOWN_H
#define COUNTDOWN_H

#include <stdbool.h>

void countdownInit(void);   // configure TIM7 for 1 Hz, interrupt enabled, not running
void countdownStart(void);  // restart from 0 so the first second is a full second
void countdownStop(void);   // freeze (win / lose / ready)
bool countdownTake(void);   // true once per elapsed second (clears the flag)

#endif