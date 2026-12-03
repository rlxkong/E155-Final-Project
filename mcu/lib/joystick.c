#include "joystick.h"
#include "adc.h"
#include "walls.h"
#include <stdlib.h>
#include <stdio.h>      // DEBUG: printf -> SEGGER Debug Terminal

// DEBUG: print joystick info every JOY_DEBUG_EVERY calls (30 calls = twice a second at 60 Hz).
// printf is slow, so printing every tick would slow the game down.
// Set JOY_DEBUG to 0 to turn all of it off.
#define JOY_DEBUG        1
#define JOY_DEBUG_EVERY  30

// initializes the state of the sprite
void joystickInitState(PlayerState *state) {
    // initializes ADC readings to the center so that the dot starts motionless
    state->raw_x = JOY_CENTER;
    state->raw_y = JOY_CENTER;
    // Start the dot centered inside the start tile (1,1).
    // (The middle of the screen can land inside a wall, which would lock the dot in place.)
    state->dot_x = START_COL * TILE_SIZE + (TILE_SIZE - DOT_SIZE) / 2;
    state->dot_y = START_ROW * TILE_SIZE + (TILE_SIZE - DOT_SIZE) / 2;
}

// Helper: converts a 12-bit ADC reading into pixel velocity (px/frame)
static int16_t computeVelocity(uint16_t adc_val) {
    int16_t d = (int16_t)adc_val - JOY_CENTER; // centers reading around 0, giving a signed deflection in [-2048, 2047]
    int16_t mag = (int16_t)abs(d); // how far the stick is pushed, ignoring direction (sign is added back at the end)

    // velocity = 0 when the joystick is in the deadzone
    if (mag < JOY_DEADZONE) {
        return 0;
    }

    // Map [JOY_DEADZONE .. 2047] linearly into [1 .. 4] px/frame:
    // just past the dead zone -> 1 px/frame (60 px/s), full tilt -> 4 px/frame (240 px/s)
    int16_t speed = 1 + ((mag - JOY_DEADZONE) * 3) / (2047 - JOY_DEADZONE);
    if (speed > 4) speed = 4; // d = -2048 is one count past 2047, so cap it

    return (d < 0) ? -speed : speed;
}

void joystickUpdate(PlayerState *state, uint8_t enable_y_axis) {
    uint32_t sum_x = 0;
    uint32_t sum_y = 0;

    // Take 4 samples per joystick per 60 Hz frame and add them up.
    // Averaging 4 readings cuts random ADC noise so the dot doesn't jitter.
    for (int i = 0; i < 4; i++) {
        sum_x += adcRead(JOY_X_CH);
        if (enable_y_axis) {
            sum_y += adcRead(JOY_Y_CH);
        }
    }

    // Divide each sum by 4 to get the average reading (>> 2 is a fast divide by 4).
    // With the Y axis off, pretend it's centered so it produces zero velocity.
    state->raw_x = (uint16_t)(sum_x >> 2);
    state->raw_y = enable_y_axis ? (uint16_t)(sum_y >> 2) : JOY_CENTER;

    // Move X (Player 1) first, then Y (Player 2). Each axis checks walls pixel by pixel
    // and stops flush against a wall, so the dot slides along walls instead of sticking.
    // Walls also replace the old screen clamp: off-screen counts as wall.
    int16_t vel_x = computeVelocity(state->raw_x);
    int16_t vel_y = enable_y_axis ? computeVelocity(state->raw_y) : 0;

#if JOY_DEBUG
    int16_t old_x = state->dot_x;       // DEBUG: remember where the dot was
    int16_t old_y = state->dot_y;
#endif

    moveDotX(state, vel_x);
    if (enable_y_axis) {
        moveDotY(state, vel_y);
    }

#if JOY_DEBUG
    // DEBUG: one line every JOY_DEBUG_EVERY ticks
    //   raw   = averaged ADC reading (0..4095, ~2048 at rest)
    //   d     = raw - 2048 (|d| < 200 is the dead zone)
    //   v     = velocity this tick, -4..+4 px
    //   moved = how far the dot actually moved; smaller than v means a wall stopped it
    static uint16_t debug_count = 0;
    if (++debug_count >= JOY_DEBUG_EVERY) {
        debug_count = 0;
        int16_t moved_x = state->dot_x - old_x;
        int16_t moved_y = state->dot_y - old_y;
        printf("P1 raw=%u d=%d v=%d moved=%d\n",
               state->raw_x, (int)state->raw_x - JOY_CENTER, vel_x, moved_x);
        printf("P2 raw=%u d=%d v=%d moved=%d dot=(%d,%d)\n",
               state->raw_y, (int)state->raw_y - JOY_CENTER, vel_y, moved_y,
               state->dot_x, state->dot_y);
    }
#endif
}