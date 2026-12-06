/*
File: main.c
Author: Rebecca Kong and Emily Ing
Email: rkong@hmc.edu and eing@hmc.edu
Date: 11/16/26
*/

#include "stm32l432xx.h"
#include <stdint.h>
#include "main.h"
#include "adc.h"
#include "joystick.h"
#include "walls.h"
#include "tick.h"
#include "countdown.h"
//#include "spi_test.h"

// seconds -> {min, sec_tens, sec_ones}, the format vga_countdown.sv takes
static uint16_t toBCD(uint16_t secs) {
    uint16_t min = secs / 60, sec = secs % 60;
    return (uint16_t)((min << 8) | ((sec / 10) << 4) | (sec % 10));
}

// Initialize SPI1 in Mode 0 (CPOL=0, CPHA=0, 8-bit MSB first) on PA4..PA7
void spi1_init(void) {
    // 1. Turn on clocks for GPIOA (CS), GPIOB (SPI pins) and SPI1
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // 2. PA4 (CS): Set to Output (01 at bit 8) and drive HIGH
    GPIOA->MODER &= ~(0b11 << 8);       // PA4
    GPIOA->MODER |=  (0b01 << 8);       // 01 = General-purpose output
    GPIOA->BSRR   =  (0b1  << 4);       // Set PA4 = 1 (CS idle high)

    // 3. PB3 (SCK), PB4 (MISO), PB5 (MOSI): Set to Alternate Function (10)
    GPIOB->MODER &= ~(0b11 << 6);       // Clear PB3 (bits 7:6)
    GPIOB->MODER |=  (0b10 << 6);       // 10 = Alternate Function

    GPIOB->MODER &= ~(0b11 << 8);       // Clear PB4 (bits 9:8)
    GPIOB->MODER |=  (0b10 << 8);       // 10 = Alternate Function

    GPIOB->MODER &= ~(0b11 << 10);      // Clear PB5 (bits 11:10)
    GPIOB->MODER |=  (0b10 << 10);      // 10 = Alternate Function

    // 4. Connect PB3, PB4, PB5 to SPI1 (AF5 = 0101)
    GPIOB->AFR[0] &= ~(0b1111 << 12);   // Clear PB3 (bits 15:12)
    GPIOB->AFR[0] |=  (0b0101 << 12);   // 0101 = AF5 (SPI1_SCK)

    GPIOB->AFR[0] &= ~(0b1111 << 16);   // Clear PB4 (bits 19:16)
    GPIOB->AFR[0] |=  (0b0101 << 16);   // 0101 = AF5 (SPI1_MISO)

    GPIOB->AFR[0] &= ~(0b1111 << 20);   // Clear PB5 (bits 23:20)
    GPIOB->AFR[0] |=  (0b0101 << 20);   // 0101 = AF5 (SPI1_MOSI)

    // 5. Very high edge speed (11) on SCK (PB3) and MOSI (PB5)
    // need this because it controls the slew rate (how fast the pin's internal transistors
    // slam voltage from 0V to 3.3 V and back down)
    // setting to very high speed (0b11) opens the pin's drive transistors so that
    // sck and mosi snap vertically between the voltage range
    GPIOB->OSPEEDR |= (0b11 << 6) | (0b11 << 10);

    // 6. Configure SPI1: Master mode, Mode 0, baud rate = /32 (BR = 100 at bit 3)
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | (0b100 << 3);

    // 7. 8-bit data size (DS = 0111 at bit 8) + 8-bit RX threshold (FRXTH = 1 at bit 12)
    // controls packet size and receive buffer
    // DS | FRXTH (defaults to 16-bit mode, so it waits for 2 bytes before raising RXNE flag. but spi1_transfer sends 1 byte at a time so we need to set FRXTH to what we have here)
    SPI1->CR2 = (0b0111 << 8) | (0b1 << 12);

    // 8. Turn SPI1 ON
    SPI1->CR1 |= SPI_CR1_SPE;
}

// Transmit and receive 1 byte over SPI1
uint8_t spi1_transfer(uint8_t data) {
    // Wait until TX FIFO has space
    while (!(SPI1->SR & SPI_SR_TXE));

    // CRITICAL: Cast DR to (uint8_t *) so STM32L4 writes 8 bits instead of 16 bits
    *(volatile uint8_t *)&SPI1->DR = data;

    // Wait until byte finishes shifting and RX FIFO has 1 byte
    while (!(SPI1->SR & SPI_SR_RXNE));
    return *(volatile uint8_t *)&SPI1->DR;
}

// Send Command 0x01 + 150 maze bytes to load FPGA Block RAM
void fpga_load_maze(const uint8_t *maze) {
    GPIOA->BSRR = GPIO_BSRR_BR4;        // Pull CS (PA4) LOW to start transaction

    spi1_transfer(0x01);                // Command 0x01: Load Maze
    for (int i = 0; i < 150; i++) {
        spi1_transfer(maze[i]);         // Send all 150 bytes (1,200 bits)
    }

    while (SPI1->SR & SPI_SR_BSY);      // Ensure final SCK edge completes
    GPIOA->BSRR = GPIO_BSRR_BS4;        // Pull CS (PA4) HIGH to finish transaction
}

// Send Command 0x02 + 6 bytes (48-bit runtime packet: dot X, dot Y, timer, flags)
void fpga_send_game_state(uint16_t dot_x, uint16_t dot_y, uint16_t timer_bcd, uint8_t mode) {
    uint8_t time_byte = (uint8_t)(timer_bcd & 0xFF);                                 // sec_tens, sec_ones
    uint8_t flags     = (uint8_t)(((timer_bcd >> 8) & 0x0F) << 4) | (mode & 0x03);   // min, mode

    GPIOA->BSRR = GPIO_BSRR_BR4;        // Pull CS (PA4) LOW

    spi1_transfer(0x02);                // Command 0x02: Update Game State
    spi1_transfer((dot_x >> 8) & 0xFF); // Byte 1: Dot X MSB
    spi1_transfer(dot_x & 0xFF);        // Byte 2: Dot X LSB
    spi1_transfer((dot_y >> 8) & 0xFF); // Byte 3: Dot Y MSB
    spi1_transfer(dot_y & 0xFF);        // Byte 4: Dot Y LSB
    spi1_transfer(time_byte);           // Byte 5: Countdown timer (seconds)
    spi1_transfer(flags);               // Byte 6: Status flags (e.g., game over)

    while (SPI1->SR & SPI_SR_BSY);
    GPIOA->BSRR = GPIO_BSRR_BS4;        // Pull CS (PA4) HIGH
}

void buttons_init(void) {
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    GPIOB->MODER &= ~((0b11 << 0) | (0b11 << 2));   // set PB0, PB1 to inputs
    GPIOB->PUPDR &= ~((0b11 << 0) | (0b11 << 2));   // clear bits
    GPIOB->PUPDR |=  ((0b01 << 0) | (0b01 << 2));   // turn on internal pull-ups (pressed = 0)
}

uint8_t button_down(void) {
    return ((GPIOB->IDR & 0b11) != 0b11);           // 1 if either is pressed
}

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
    joystickInitState(&player);

    uint16_t seconds_left = GAME_TIME_S;    // countdown
    uint8_t  mode = MODE_PLAYING;           // playing, won, or lost (game state)
    uint8_t  button_was_down = 0;           // whether a button was pushed on the last tick
    uint16_t hold_ticks = 0;                // how many ticks a button has been held

    countdownInit();                // TIM7, stopped (restart)
    tickInit();                     // TIM6, 60 Hz
    printf("timers started\n");
    countdownStart();               // round starts now (start countdown)

    while (1) {
        while(!tickTake());         // wait for the 60Hz tick
        static int first = 1;
        if (first) { printf("first tick\n"); first = 0; }   // 4. if missing, TIM6's interrupt never fires

        // checks one button press
        uint8_t btn = button_down();
        uint8_t btn_pressed = btn && !button_was_down;
        button_was_down = btn;

        // hold either joystick button for 5s to restart the game (for mid game restart purposes)
        hold_ticks = btn ? hold_ticks + 1 : 0;
        if (hold_ticks == 300) {                    // 300 ticks = 5 s at 60 Hz
            joystickInitState(&player);             // dot back to the start tile
            seconds_left = GAME_TIME_S;             // timer back to 2:00
            mode = MODE_PLAYING;
            countdownStart();                       // restart TIM7 so the first second is full
        }

        if (mode == MODE_PLAYING) {
            // Read both sticks and move the dot
            joystickUpdate(&player, 1);

            // if dot reaches goal game is won and clock freezes
            if (dotAtGoal(&player)) {
                mode = MODE_WON;
                countdownStop();
            }
            // continue counting down
            else if (countdownTake() && seconds_left > 0) {
                seconds_left--;
                // lose if run out of time
                if (seconds_left == 0) {
                    mode = MODE_LOST;
                    countdownStop();
                }
            }
        }
        // while playing ignore buttons
        else if (btn_pressed) {
            joystickInitState(&player);
            seconds_left = GAME_TIME_S;
            mode = MODE_PLAYING;
            countdownStart();
        }

        // every tick send the dot position, time, and mode to FPGA
        fpga_send_game_state((uint16_t)player.dot_x, (uint16_t)player.dot_y, toBCD(seconds_left), mode);
    }
}


// Example initial game state: dot at center (320, 240), 60s timer, flags = 0
//    fpga_send_game_state(320, 240, 60, 0x00);