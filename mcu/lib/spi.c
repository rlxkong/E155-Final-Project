// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// spi.c
// 12/7/2026
// Purpose: SPI1 driver (MCU = controller). Only talks to the hardware;
//          what the bytes mean is decided in fpga.c. Pins are set in spi.h.

#include "spi.h"

void spi1_init(void) {
    // 1. Turn on clocks for the CS port, the SPI port and SPI1
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // 2. CS: general-purpose output (01), idle HIGH
    //    MODER has 2 bits per pin, so pin n lives at bit 2n
    GPIOA->MODER &= ~(0b11 << (2 * CS_PIN));
    GPIOA->MODER |=  (0b01 << (2 * CS_PIN));
    GPIOA->BSRR   =  (1 << CS_PIN);

    // 3. SCK, CIPO, COPI: alternate function (10)
    GPIOB->MODER &= ~((0b11 << (2 * SCK_PIN)) | (0b11 << (2 * SDO_PIN)) | (0b11 << (2 * SDI_PIN)));
    GPIOB->MODER |=  ((0b10 << (2 * SCK_PIN)) | (0b10 << (2 * SDO_PIN)) | (0b10 << (2 * SDI_PIN)));

    // 4. Connect SCK, CIPO, COPI to SPI1 (AF5)
    //    AFR[0] has 4 bits per pin and covers pins 0-7 (all three SPI pins are below 8)
    GPIOB->AFR[0] &= ~((0b1111 << (4 * SCK_PIN)) | (0b1111 << (4 * SDO_PIN)) | (0b1111 << (4 * SDI_PIN)));
    GPIOB->AFR[0] |=  ((SPI_AF << (4 * SCK_PIN)) | (SPI_AF << (4 * SDO_PIN)) | (SPI_AF << (4 * SDI_PIN)));

    // 5. Very high edge speed (11) on SCK and COPI
    // controls the slew rate: how fast the pin's drive transistors swing between 0 V and 3.3 V,
    // so SCK and COPI have sharp edges
    GPIOB->OSPEEDR &= ~((0b11 << (2 * SCK_PIN)) | (0b11 << (2 * SDI_PIN)));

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
    GPIOA->BSRR = (1 << (CS_PIN + 16));   // upper half of BSRR resets (drives low)
}

void spi1_cs_high(void) {
    while (SPI1->SR & SPI_SR_BSY);          // make sure the final SCK edge has finished
    GPIOA->BSRR = (1 << CS_PIN);          // lower half of BSRR sets (drives high)
}