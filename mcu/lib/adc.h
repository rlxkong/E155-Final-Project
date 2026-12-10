// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// adc.h
// 12/3/2026

#ifndef ADC_H
#define ADC_H

#include <stdint.h>
#include <stm32l432xx.h>

// pin definitions
#define JOY_X_PIN     5     // PA5, Nucleo A4 <- Player 1 joystick VRx
#define JOY_Y_PIN     6     // PA6, Nucleo A5 <- Player 2 joystick VRy

// STM32L432KC ADC1 channel mapping for PA5 and PA6
#define JOY_X_CH 10   // PA5 (Nucleo pin A4) = ADC1_IN10, Player 1 VRx
#define JOY_Y_CH 11   // PA6 (Nucleo pin A5) = ADC1_IN11, Player 2 VRy

// Initializes GPIOA pins (PA5, PA6) and configures ADC1 for 12-bit conversions
void adcInit(void);

// Performs a single 12-bit conversion (0 to 4095) on the given ADC1 channel
uint16_t adcRead(uint8_t channel);

#endif // ADC_H