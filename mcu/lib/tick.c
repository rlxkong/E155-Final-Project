/*
File: tick.c
Summary: TIM6 -> 60 Hz update interrupt.
         Prescaler makes a 1 MHz count; ARR = 16667 counts -> 59.999 Hz.
*/

#include "tick.h"
#include "stm32l432xx.h"

// 60Hz flag (raises 60 times per second)
static volatile bool s_tick = false;

// intialize tick
void tickInit(void) {
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM6EN;

    TIM6->PSC  = (SystemCoreClock / 1000000u) - 1;  // 1 us per count
    TIM6->ARR  = 16667 - 1;                         // 16.667 ms
    TIM6->EGR  = TIM_EGR_UG;                        // load PSC/ARR now
    TIM6->SR   = 0;                                 // clear the UIF that UG just set
    TIM6->DIER |= TIM_DIER_UIE;                     // interrupt on update

    NVIC_EnableIRQ(TIM6_DAC_IRQn);
    TIM6->CR1 |= TIM_CR1_CEN;
}

// interrupt occurs and sets tick to true
void TIM6_DAC_IRQHandler(void) {
    if (TIM6->SR & TIM_SR_UIF) {
        TIM6->SR = ~TIM_SR_UIF;     // clear flag
        s_tick = true;
    }
}

// check and lower flag
bool tickTake(void) {
    if (!s_tick) return false;
    s_tick = false;
    return true;
}