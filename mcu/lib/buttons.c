// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// buttons.c
// 12/7/2026
// Purpose: Joystick push buttons on PB0 / PB1. Press detection and the 5 s hold
//          restart are handled in game_end.c.

#include "buttons.h"
#include "stm32l432xx.h"

void buttons_init(void) {
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    GPIOB->MODER &= ~((0b11 << (2*BTN1_PIN)) | (0b11 << (2*BTN2_PIN)));   // PB0, PB1 inputs (00)
    GPIOB->PUPDR &= ~((0b11 << (2*BTN1_PIN)) | (0b11 << (2*BTN2_PIN)));
    GPIOB->PUPDR |=  ((0b01 << (2*BTN1_PIN)) | (0b01 << (2*BTN2_PIN)));   // pull-ups (pressed = 0)
}

uint8_t button_down(void) {
    return ((GPIOB->IDR & 0b11) != 0b11);           // 1 if either is pressed
}