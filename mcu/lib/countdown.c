/*
File: countdown.c
Summary: TIM7 -> 1 Hz update interrupt.
         TIM7 is a basic timer with a 16-bit prescaler and 16-bit ARR, so 1 s is
         split into a 10 kHz count (PSC) and 10,000 counts (ARR):
             f_update = SystemCoreClock / (PSC + 1) / (ARR + 1)
                      = SystemCoreClock / (SystemCoreClock / 10 kHz) / 10,000 = 1 Hz
         Works at 4 MHz (PSC = 399) or 80 MHz (PSC = 7999); both fit in 16 bits.
*/

#include "countdown.h"
#include "stm32l432xx.h"

// flag that sets to true once per a second
static volatile bool s_second = false;

// instantiate countdown
void countdownInit(void) {
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM7EN;          // turns on clock for the timer

    TIM7->CR1  &= ~TIM_CR1_CEN;                     // stopped until countdownStart()
    TIM7->PSC   = (SystemCoreClock / 10000u) - 1;   // 10 kHz count
    TIM7->ARR   = 10000u - 1;                       // 10,000 counts = 1 s
    TIM7->EGR   = TIM_EGR_UG;                       // load PSC/ARR now
    TIM7->SR    = 0;                                // clear the UIF that UG just set
    TIM7->DIER |= TIM_DIER_UIE;                     // interrupt on update (overflow)

    // the 60Hz game tick is prioritized as it affects VGA timings
    NVIC_SetPriority(TIM7_IRQn, 2);                 // below the 60 Hz tick is fine
    NVIC_EnableIRQ(TIM7_IRQn);
}

// restarts second from 0
void countdownStart(void) {
    TIM7->CR1 &= ~TIM_CR1_CEN;
    TIM7->CNT  = 0;                                 // full first second
    TIM7->SR   = 0;
    s_second   = false;
    TIM7->CR1 |= TIM_CR1_CEN;
}

// stops the timer so it freezes once game over
void countdownStop(void) {
    TIM7->CR1 &= ~TIM_CR1_CEN;
    s_second   = false;
}

// interrupt request, clears flag and sets second to true
void TIM7_IRQHandler(void) {
    if (TIM7->SR & TIM_SR_UIF) {
        TIM7->SR = ~TIM_SR_UIF;                     // clear flag (rc_w0 bit)
        s_second = true;
    }
}

// reset second count and makes each second counted exactly once
bool countdownTake(void) {
    if (!s_second) return false;
    s_second = false;
    return true;
}