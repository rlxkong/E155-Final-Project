// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// buttons.h
// 12/7/2026
// Purpose: Joystick push buttons on PB0 (Player 1) and PB1 (Player 2).
//          Active low with internal pull-ups.

#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>
#include <stm32l432xx.h>

// pin definitions
#define BTN1_PIN      0     // PB0, Nucleo D3 <- Player 1 joystick SW
#define BTN2_PIN      1     // PB1, Nucleo D6 <- Player 2 joystick SW

// PB0, PB1 as inputs with pull-ups
void buttons_init(void);

// 1 if either button is currently pressed
uint8_t button_down(void);

#endif // BUTTONS_H