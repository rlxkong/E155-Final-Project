/*
File: tick.h
Summary: 60 Hz game tick from TIM6. The interrupt only sets a flag;
         all work (ADC, game logic, SPI) runs in the main loop.
*/
#ifndef TICK_H
#define TICK_H

#include <stdbool.h>

void tickInit(void);        // TIM6 update interrupt at 60 Hz
bool tickTake(void);        // true once per tick (clears the flag)

#endif