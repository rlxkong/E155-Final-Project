#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdint.h>

// Calibration constants from the proposal calculations
#define JOY_CENTER      2048    // Ideal midpoint of 12-bit ADC (0..4095)
#define JOY_MAX         4095    // Largest 12-bit ADC reading
#define JOY_DEADZONE    200     // Ignore jitter within +/-200 counts (~10% travel)
#define SCREEN_W        640     // VGA active width in pixels
#define SCREEN_H        480     // VGA active height in pixels
#define DOT_SIZE        8      // Matches 8x8 sprite in vga_player

// Holds raw ADC averages and current screen coordinates of the dot
typedef struct {
    uint16_t raw_x;
    uint16_t raw_y;
    int16_t  dot_x;
    int16_t  dot_y;
} PlayerState;

// Measures each stick's resting reading and uses it as "center" from then on.
// Call once at startup, after adcInit(), with hands OFF the sticks.
void joystickCalibrate(void);

// Puts the dot in the middle of the start tile, motionless
void joystickInitState(PlayerState *state);

// Samples each joystick 4 times, applies dead-zone/scaling, and moves the dot (stopping at walls)
void joystickUpdate(PlayerState *state, uint8_t enable_y_axis);

#endif // JOYSTICK_H