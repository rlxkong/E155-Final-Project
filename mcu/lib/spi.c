// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// spi.c
// 12/7/2026
// Purpose: SPI1 driver (MCU = controller). Only talks to the hardware;
//          what the bytes mean is decided in fpga.c.

#include "spi.h"
#include "stm32l432xx.h"

void spi1_init(void) {
    // 1. Turn on clocks for GPIOA (CS), GPIOB (SPI pins) and SPI1
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // 2. PA4 (CS): general-purpose output (01), idle HIGH
    GPIOA->MODER &= ~(0b11 << 8);
    GPIOA->MODER |=  (0b01 << 8);
    GPIOA->BSRR   =  (0b1  << 4);

    // 3. PB3 (SCK), PB4 (CIPO), PB5 (COPI): alternate function (10)
    GPIOB->MODER &= ~((0b11 << 6) | (0b11 << 8) | (0b11 << 10));
    GPIOB->MODER |=  ((0b10 << 6) | (0b10 << 8) | (0b10 << 10));

    // 4. Connect PB3, PB4, PB5 to SPI1 (AF5 = 0101)
    GPIOB->AFR[0] &= ~((0b1111 << 12) | (0b1111 << 16) | (0b1111 << 20));
    GPIOB->AFR[0] |=  ((0b0101 << 12) | (0b0101 << 16) | (0b0101 << 20));

    // 5. Very high edge speed (11) on SCK (PB3) and COPI (PB5)
    // controls the slew rate: how fast the pin's drive transistors swing between 0 V and 3.3 V,
    // so SCK and COPI have sharp edges
    GPIOB->OSPEEDR |= (0b11 << 6) | (0b11 << 10);

    // 6. Controller mode, Mode 0 (CPOL = 0, CPHA = 0), software CS, baud = f_PCLK / 32 (BR = 100)
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | (0b100 << 3);

    // 7. 8-bit data size (DS = 0111) + 8-bit RX threshold (FRXTH = 1)
    // FRXTH defaults to 16-bit, which would wait for 2 bytes before raising RXNE;
    // spi1_transfer sends 1 byte at a time, so the threshold must be 8 bits
    SPI1->CR2 = (0b0111 << 8) | (0b1 << 12);

    // 8. Turn SPI1 on
    SPI1->CR1 |= SPI_CR1_SPE;
}

uint8_t spi1_transfer(uint8_t data) {
    // Wait until the TX FIFO has space
    while (!(SPI1->SR & SPI_SR_TXE));

    // Cast DR to (uint8_t *) so the STM32L4 writes 8 bits instead of 16
    *(volatile uint8_t *)&SPI1->DR = data;

    // Wait until the byte finishes shifting and the RX FIFO has 1 byte
    while (!(SPI1->SR & SPI_SR_RXNE));
    return *(volatile uint8_t *)&SPI1->DR;
}

void spi1_cs_low(void) {
    GPIOA->BSRR = GPIO_BSRR_BR4;
}

void spi1_cs_high(void) {
    while (SPI1->SR & SPI_SR_BSY);      // make sure the final SCK edge has finished
    GPIOA->BSRR = GPIO_BSRR_BS4;
}