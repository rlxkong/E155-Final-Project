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

// Each stick's real resting reading. Start at the ideal 2048, then
// joystickCalibrate() replaces them with measured values.
static uint16_t center_x = JOY_CENTER;
static uint16_t center_y = JOY_CENTER;

// Read one channel 16 times and return the average
static uint16_t averageReading(uint8_t channel) {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += adcRead(channel);
    }
    return (uint16_t)(sum / 16);
}

// Measure where each stick rests. Cheap joysticks rarely rest at exactly 2048,
// and a center that's off by more than the dead zone makes the dot drift on its own.
void joystickCalibrate(void) {
    center_x = averageReading(JOY_X_CH);
    center_y = averageReading(JOY_Y_CH);
#if JOY_DEBUG
    printf("calibrated centers: P1 = %u, P2 = %u (ideal 2048)\n", center_x, center_y);
#endif
}

// initializes the state of the sprite
void joystickInitState(PlayerState *state) {
    // initializes ADC readings to the center so that the dot starts motionless
    state->raw_x = center_x;
    state->raw_y = center_y;
    // Start the dot centered inside the start tile at row 4 in the first maze tile.
    // (The middle of the screen can land inside a wall, which would lock the dot in place.)
    state->dot_x = MAZE_X_OFFSET + START_COL * TILE_SIZE + (TILE_SIZE - DOT_SIZE) / 2;          // maze starts 8 px in
    state->dot_y = START_ROW * TILE_SIZE + (TILE_SIZE - DOT_SIZE) / 2;
}

// Helper: converts a 12-bit ADC reading into pixel velocity (px/frame)
static int16_t computeVelocity(uint16_t adc_val, uint16_t center) {
    int32_t d = (int32_t)adc_val - center; // signed deflection from where this stick rests
    int32_t mag = (d < 0) ? -d : d;        // how far the stick is pushed, ignoring direction (sign is added back at the end)

    // velocity = 0 when the joystick is in the deadzone
    if (mag < JOY_DEADZONE) {
        return 0;
    }

    // How far the stick CAN go in this direction. With an off-center stick the two sides
    // differ (center 1538: 1538 counts to the low end, 2557 to the high end), so each side
    // is scaled by its own range and full tilt gives 4 px/frame both ways.
    int32_t full = (d < 0) ? center : (JOY_MAX - center);
    if (full <= JOY_DEADZONE) return 0;    // safety: no room past the dead zone

    // Map [JOY_DEADZONE .. full] linearly into [1 .. 4] px/frame:
    // just past the dead zone -> 1 px/frame (60 px/s), full tilt -> 4 px/frame (240 px/s)
    int32_t speed = 1 + ((mag - JOY_DEADZONE) * 3) / (full - JOY_DEADZONE);
    if (speed > 4) speed = 4;

    return (int16_t)((d < 0) ? -speed : speed);
}

uint8_t joystickUpdate(PlayerState *state, uint8_t enable_y_axis) {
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
    state->raw_y = enable_y_axis ? (uint16_t)(sum_y >> 2) : center_y;

    // Move X (Player 1) first, then Y (Player 2). Each axis checks walls pixel by pixel
    // and stops flush against a wall, so the dot slides along walls instead of sticking.
    // Walls also replace the old screen clamp: off-screen counts as wall.
    int16_t vel_x = computeVelocity(state->raw_x, center_x);
    int16_t vel_y = enable_y_axis ? computeVelocity(state->raw_y, center_y) : 0;

#if JOY_DEBUG
    int16_t old_x = state->dot_x;       // DEBUG: remember where the dot was
    int16_t old_y = state->dot_y;
#endif

    // Remember whether either axis ran into a wall (game_end.c takes a life for it)
    uint8_t hit = moveDotX(state, vel_x);
    if (enable_y_axis) {
        hit |= moveDotY(state, vel_y);
    }

#if JOY_DEBUG
    // DEBUG: two lines every JOY_DEBUG_EVERY ticks
    //   raw   = averaged ADC reading (0..4095)
    //   d     = raw - this stick's calibrated center (|d| < 200 is the dead zone)
    //   v     = velocity this tick, -4..+4 px
    //   moved = how far the dot actually moved; smaller than v means a wall stopped it
    static uint16_t debug_count = 0;
    if (++debug_count >= JOY_DEBUG_EVERY) {
        debug_count = 0;
        int moved_x = state->dot_x - old_x;
        int moved_y = state->dot_y - old_y;
        printf("P1 raw=%u d=%d v=%d moved=%d\n",
               state->raw_x, (int)state->raw_x - center_x, vel_x, moved_x);
        printf("P2 raw=%u d=%d v=%d moved=%d dot=(%d,%d)\n",
               state->raw_y, (int)state->raw_y - center_y, vel_y, moved_y,
               state->dot_x, state->dot_y);
    }
#endif

    return hit;
}

// Menu: -1 / 0 / +1 per stick, only when pushed well past the dead zone (JOY_FLICK counts).
// Uses the same sign as computeVelocity, so "right" in the menu is the way the dot goes right.
void joystickReadDirections(int8_t *p1_dir, int8_t *p2_dir) {
    uint32_t sum_x = 0, sum_y = 0;
    for (int i = 0; i < 4; i++) {
        sum_x += adcRead(JOY_X_CH);
        sum_y += adcRead(JOY_Y_CH);
    }
    int32_t dx = (int32_t)(sum_x >> 2) - center_x;
    int32_t dy = (int32_t)(sum_y >> 2) - center_y;

    *p1_dir = (dx > JOY_FLICK) ? 1 : (dx < -JOY_FLICK) ? -1 : 0;
    *p2_dir = (dy > JOY_FLICK) ? 1 : (dy < -JOY_FLICK) ? -1 : 0;
}