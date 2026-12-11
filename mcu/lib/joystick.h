#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdint.h>

// Calibration constants from the proposal calculations
#define JOY_CENTER      2048    // Ideal midpoint of 12-bit ADC (0..4095)
#define JOY_MAX         4095    // Largest 12-bit ADC reading
#define JOY_DEADZONE    200     // Ignore jitter within +/-200 counts (~10% travel)
#define JOY_FLICK       1000    // Menu: a stick counts as "pushed" past this many counts from center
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

// Samples each joystick 4 times, applies dead-zone/scaling, and moves the dot (stopping at walls).
// Returns 1 if the dot was pushed into a wall this tick (used for losing lives).
uint8_t joystickUpdate(PlayerState *state, uint8_t enable_y_axis);

// Menu: which way each stick is pushed, -1 / 0 / +1, only past JOY_FLICK counts from center.
// p1_dir: Player 1 left (-1) / right (+1).  p2_dir: Player 2 one way (-1) / the other (+1).
// Does not move the dot.
void joystickReadDirections(int8_t *p1_dir, int8_t *p2_dir);

#endif // JOYSTICK_H