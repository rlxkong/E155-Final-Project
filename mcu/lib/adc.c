// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// adc.c
// 12/1/2026
// Purpose: To initialize the adc logic and read adc

#include "adc.h"
#include "stm32l432xx.h"

void adcInit(void) {
    // Enable peripheral clocks for GPIOA and ADC1
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;

    // Select System Clock (SYSCLK) as the ADC clock source (defaults to No Clock on STM32L4)
    RCC->CCIPR |= (0b11 << RCC_CCIPR_ADCSEL_Pos);

    // Configure PA0 and PA1 as Analog Inputs (MODER = 0b11)
    GPIOA->MODER |= (0b11 << 0) | (0b11 << 2); // p. 267 of rm

    // Exit ADC deep-power-down mode and turn on the internal voltage regulator
    // we need this because the STM is a low-power mcu, so the adc starts asleep after reset in "deep power-down" mode to save electricity
    // without this the ADC circuit has no power 
    ADC1->CR &= ~ADC_CR_DEEPPWD;
    ADC1->CR |= ADC_CR_ADVREGEN;

    // Wait ~20 us for the ADC voltage regulator to stabilize (power needs time to turn on)
    for (volatile int i = 0; i < 1000; i++);

    // Run single-ended calibration to minimize offset error
    // we need this because no two microchips out of the factory are exactly identical, causing small offset error (ex: reading a few counts high/low at 0 V)
    // telling the mcu to internally measure its offset error and correct the value in hardware; necessary to get cleaner mapping for the joystick
    // using single ended because it measures 1 pin relative to ground (which is how joystick potentiometers work)
    ADC1->CR &= ~ADC_CR_ADCALDIF; // configuring calibration for single-ended inputs
    ADC1->CR |= ADC_CR_ADCAL; // triggers calibration sequence
    while (ADC1->CR & ADC_CR_ADCAL); // Wait until calibration completes

    // Set sampling time to 24.5 ADC clock cycles for channels 5 (PA0) and 6 (PA1)
    // Longer sample time ensures high-impedance joystick potentiometers settle accurately
    ADC1->SMPR1 &= ~((0b111 << (JOY_X_CH * 3)) | (0b111 << (JOY_Y_CH * 3))); // *3 since each SMP is 3 bits wide (p.464 of rm)
    ADC1->SMPR1 |=  ((0b011 << (JOY_X_CH * 3)) | (0b011 << (JOY_Y_CH * 3)));

    // Clear the ADRDY flag, enable ADC1, and wait until it is ready
    ADC1->ISR |= ADC_ISR_ADRDY; // clears status flags
    ADC1->CR  |= ADC_CR_ADEN; // enables ADC1
    while (!(ADC1->ISR & ADC_ISR_ADRDY)); // waiting until ADRDY is set, which confirms that ADC is powered and ready
}

uint16_t adcRead(uint8_t channel) {
    // Set regular conversion sequence length to 1 (L[3:0] = 0) and select target channel in SQ1
    // need to tell ADC which pin to measure and how many measurements to take. 
    // writing channel into SQ1 tells hardware which joystick wire to connect to the converter
    // &'ing the channel and 0x1F acts as a safety net to keep the lowest 5 bits and forces upper 3 bits to 0, preventing an accidental out-of-range input (I still don't understand this 100%)
    ADC1->SQR1 = ((uint32_t)(channel & 0x1F) << ADC_SQR1_SQ1_Pos); // RM p. 468

    // Start the ADC conversion
    ADC1->CR |= ADC_CR_ADSTART;

    // Wait until the End of Conversion (EOC) flag is set
    while (!(ADC1->ISR & ADC_ISR_EOC));

    // Reading the Data Register (DR) returns the 12-bit result and automatically clears EOC
    return (uint16_t)(ADC1->DR & 0x0FFF);
}