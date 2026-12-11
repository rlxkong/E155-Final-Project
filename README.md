# Two-Pilot Maze

**HMC E155 Final Project, Fall 2026**
Emily Ing (eing@g.hmc.edu) and Rebecca Kong (rkong@g.hmc.edu)

Two-Pilot Maze is a cooperative two-player maze game shown on a VGA monitor. Both players steer the same dot: Player 1's joystick moves it only left and right, and Player 2's joystick moves it only up and down. To reach the goal before the 2:00 countdown runs out, they have to work together.

An STM32L432KC microcontroller reads the joysticks with its ADC, runs the game logic, and sends the game state over SPI to an iCE40 UP5K FPGA. The FPGA stores the maze in block RAM and draws every frame directly to the monitor at 640 × 480, 60 Hz.

**Project website:** [Two Player Maze](https://eing523.github.io/e155-final-project-site/). The website has the full design write-up, block diagrams, schematics, and results.

## Where to Find Things

| Folder | Contents |
|---|---|
| `mcu/src/` | STM32 code: instantiating the MCU code. |
| `mcu/lib/` | STM32 code: ADC and joystick drivers, game timers, wall collisions, win/lose logic, and the SPI link to the FPGA. Start with `main.c`. |
| `fpga/src/` | iCE40 SystemVerilog: PLL, VGA timing, SPI receiver, maze RAM, and the pixel renderer. Start with `vga_top.sv`. |
| `fpga/testbenches/` | Simulation testbenches for VGA timing, SPI, the maze lookup, and the renderer. |
| `website/` | Quarto source for the project website. |
