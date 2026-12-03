// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 12/2/2026
// Summary: Test top level for the whole VGA side. Same ports as vga_top, so the same
//          pin constraints work: set this file as the top module in Radiant to run
//          the test, and set vga_top back when the MCU is connected.
//
//          vga_state_test plays the MCU and sends the maze + a game-state packet every
//          frame over SPI. The dot position, timer, and mode the renderer draws all come
//          out of fpga_spi_top's game_state, so this checks the same path the real game uses.
//
//          What you should see on the monitor, on repeat:
//            READY   3 s   maze, red dot in the top-left start tile, timer 0:20
//            PLAYING 21 s  dot bouncing around (it ignores walls), timer counting 0:20 -> 0:00
//            WON     3 s   dot in the goal tile on the right edge (win screen once you add it)
//            LOST    3 s   timer at 0:00 (game-over screen once you add it)
//          The mode is also on mode_dbg; route it to LEDs if you want to see it directly.

module vga_state_test_top(
    input  logic clk_12mhz,
    input  logic reset_n,
    output logic hsync,
    output logic vsync,
    output logic r,
    output logic g,
    output logic b
);

    logic        clk_pixel, locked;
    logic        timing_reset;
    logic [9:0]  x, y;
    logic        hs, vs, video_on;

    logic [9:0]  player_posx, player_posy;
    logic [11:0] countdown;
    logic [1:0]  game_mode, mode_dbg;

    logic        spi_sck, spi_sdi, spi_cs, spi_sdo;
    logic [7:0]  vga_raddr, vga_rdata;
    logic [47:0] game_state;

    // pixel clock (25.125 MHz)
    clk_divider pll(
        .clk_12mhz(clk_12mhz),
        .clk_25mhz(clk_pixel),
        .locked(locked)
    );

    assign timing_reset = reset_n & locked;

    // fake MCU: talks to the FPGA only through SPI
    vga_state_test test(
        .clk(clk_pixel),
        .reset_n(timing_reset),
        .x(x),
        .y(y),
        .spi_sck(spi_sck),
        .spi_sdi(spi_sdi),
        .spi_cs(spi_cs),
        .mode_dbg(mode_dbg)
    );

    // SPI receiver: maze -> block RAM, game state -> game_state
    fpga_spi_top spi(
        .clk(clk_pixel),
        .sck(spi_sck),
        .sdi(spi_sdi),
        .sdo(spi_sdo),
        .cs(spi_cs),
        .vga_raddr(vga_raddr),
        .vga_rdata(vga_rdata),
        .game_state(game_state)
    );

    // Unpack game_state (byte layout from fpgaSendFrame() in mcu_game/fpga_link.c)
    assign player_posx = game_state[41:32];
    assign player_posy = game_state[25:16];
    assign game_mode   = game_state[15:14];     // 0 ready, 1 playing, 2 won, 3 lost
    assign countdown   = game_state[11:0];

    // pixel coordinates and sync
    vga_window_timing timing(
        .clk(clk_pixel),
        .reset_n(timing_reset),
        .x(x),
        .y(y),
        .hsync(hs),
        .vsync(vs),
        .video_on(video_on)
    );

    // drawing (game_mode isn't used by vga_renderer yet: connect it once the
    // win / game-over screens take a mode input)
    vga_renderer sprites(
        .clk(clk_pixel),
        .x(x),
        .y(y),
        .video_on(video_on),
        .player_x(player_posx),
        .player_y(player_posy),
        .time_left(countdown),
        .vga_raddr(vga_raddr),
        .vga_rdata(vga_rdata),
        .game_state(game_state),
        .r(r),
        .g(g),
        .b(b)
    );

    assign hsync = hs;
    assign vsync = vs;

endmodule