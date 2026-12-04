// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 12/2/2026
// Summary: Full fake MCU for testing the whole FPGA/VGA side without the STM32.
//          Unlike moving_sprite_test (which drives spr_x/spr_y/time_bcd straight into
//          the renderer), this module sends EVERYTHING over SPI, exactly like
//          mcu_game/fpga_link.c does, so the real data path gets tested:
//
//              fake MCU --SPI--> fpga_spi --> fpga_spi_top --> game_state[47:0] --> renderer
//
//          1) Right after reset / PLL lock: maze packet
//                 CS low | 0x01 | 150 maze bytes | CS high
//          2) Every frame after that, at the start of vertical blanking: game-state packet
//                 CS low | 0x02 | 6 bytes | CS high
//             with the same byte layout as fpgaSendFrame():
//                 byte 0-1: dot_x  (16 bits, top-left pixel)
//                 byte 2-3: dot_y  (16 bits, top-left pixel)
//                 byte 4:   {mode[1:0], 2'b00, time_bcd[11:8]}
//                 byte 5:   time_bcd[7:0]
//             so on the FPGA side:
//                 game_state[41:32] = dot_x,  game_state[25:16] = dot_y,
//                 game_state[15:14] = mode,   game_state[11:0]  = time_bcd (M:SS)
//
//          It cycles through every game mode so each screen can be checked by eye:
//
//              READY   (mode 0): dot parked on the start tile, timer full, SCREEN_SECS seconds
//              PLAYING (mode 1): dot bounces around the screen, timer counts down to 0:00
//              WON     (mode 2): dot parked on the goal tile, SCREEN_SECS seconds
//              LOST    (mode 3): timer shows 0:00, SCREEN_SECS seconds
//              ... then back to READY, forever.
//
//          Timing: a game-state packet is 7 bytes * 8 bits * 2 * SCK_HALF = 896 clocks with
//          SCK_HALF = 8, and the maze packet is 19,328 clocks. Both fit easily in the
//          36,000-clock vertical blanking interval, so the picture never changes mid-frame.

module vga_state_test #(
    parameter logic [9:0]  STEP           = 10'd2,     // pixels moved per frame while PLAYING (120 px/s)
    parameter logic [9:0]  MAX_X          = 10'd632,   // 640 - 8: rightmost top-left corner
    parameter logic [9:0]  MAX_Y          = 10'd472,   // 480 - 8: lowest top-left corner
    parameter logic [9:0]  START_X        = 10'd20,    // start tile (col 1, row 1), dot centered in the 16-px tile
    parameter logic [9:0]  START_Y        = 10'd20,
    parameter logic [9:0]  GOAL_X         = 10'd628,   // goal tile (col 39, row 28), matches game.h
    parameter logic [9:0]  GOAL_Y         = 10'd452,
    parameter logic [11:0] START_TIME     = 12'h020,   // 0:20, short so every screen shows up quickly
    parameter int          FRAMES_PER_SEC = 60,        // set to 1 in simulation to speed it up (max 63)
    parameter int          SCREEN_SECS    = 3,         // seconds READY / WON / LOST each stay up (max 15)
    parameter int          SCK_HALF       = 8          // clk cycles per SCK half period (8 -> 1.57 MHz), keep <= 14
)(
    input  logic        clk,            // pixel clock
    input  logic        reset_n,
    input  logic [9:0]  x, y,           // from vga_window_timing
    // Fake MCU SPI master -> fpga_spi_top
    output logic        spi_sck,
    output logic        spi_sdi,        // MOSI
    output logic        spi_cs,         // active low
    // Mode being sent, for an LED or the logic analyzer (optional)
    output logic [1:0]  mode_dbg
);

    // Game modes, same numbers as GameMode in mcu_game/game.h
    localparam logic [1:0] M_READY   = 2'd0;
    localparam logic [1:0] M_PLAYING = 2'd1;
    localparam logic [1:0] M_WON     = 2'd2;
    localparam logic [1:0] M_LOST    = 2'd3;

    logic        frame_tick;            // high for one clock per frame
    logic        sec_tick;              // high on the frame_tick that ends a second
    logic [5:0]  frame_cnt;             // counts frames up to one second
    logic [3:0]  screen_cnt;            // seconds spent on the current READY / WON / LOST screen

    logic [1:0]  mode;
    logic [9:0]  dot_x, dot_y;
    logic        right, down;           // current direction of travel while PLAYING
    logic [11:0] time_bcd;              // {min, sec_tens, sec_ones}

    // First pixel of the first blanking line: once per frame, while nothing is drawn
    assign frame_tick = (x == 10'd0) && (y == 10'd480);
    assign sec_tick   = frame_tick && (frame_cnt == FRAMES_PER_SEC - 1);
    assign mode_dbg   = mode;

    // One second less, in BCD (M:SS). Only called when the time isn't 0:00.
    function automatic logic [11:0] bcd_dec(input logic [11:0] t);
        if (t[3:0] != 4'd0)                         // x:x5 -> x:x4
            bcd_dec = {t[11:4], t[3:0] - 4'd1};
        else if (t[7:4] != 4'd0)                    // 1:40 -> 1:39
            bcd_dec = {t[11:8], t[7:4] - 4'd1, 4'd9};
        else                                        // 1:00 -> 0:59
            bcd_dec = {t[11:8] - 4'd1, 4'd5, 4'd9};
    endfunction

    // ------------------------------------------------------------------
    // Frame counter -> one sec_tick per second
    // ------------------------------------------------------------------
    always_ff @(posedge clk) begin
        if (~reset_n)
            frame_cnt <= 6'd0;
        else if (frame_tick)
            frame_cnt <= (frame_cnt == FRAMES_PER_SEC - 1) ? 6'd0 : frame_cnt + 6'd1;
    end

    // ------------------------------------------------------------------
    // Fake game: READY -> PLAYING -> WON -> LOST -> READY ...
    // Everything changes only on frame_tick (start of vertical blanking).
    // ------------------------------------------------------------------
    always_ff @(posedge clk) begin
        if (~reset_n) begin
            mode       <= M_READY;
            screen_cnt <= 4'd0;
            dot_x      <= START_X;
            dot_y      <= START_Y;
            right      <= 1'b1;
            down       <= 1'b1;
            time_bcd   <= START_TIME;
        end
        else if (frame_tick) begin
            case (mode)
                M_READY: begin
                    dot_x    <= START_X;
                    dot_y    <= START_Y;
                    right    <= 1'b1;
                    down     <= 1'b1;
                    time_bcd <= START_TIME;
                    if (sec_tick) begin
                        if (screen_cnt == SCREEN_SECS - 1) begin
                            screen_cnt <= 4'd0;
                            mode       <= M_PLAYING;
                        end
                        else
                            screen_cnt <= screen_cnt + 4'd1;
                    end
                end

                M_PLAYING: begin
                    // Sprite: move STEP pixels per frame, reverse direction at each edge
                    if (right) begin
                        if (dot_x + STEP > MAX_X) right <= 1'b0;    // would pass the right edge: turn
                        else                      dot_x <= dot_x + STEP;
                    end
                    else begin
                        if (dot_x < STEP)         right <= 1'b1;    // would pass the left edge: turn
                        else                      dot_x <= dot_x - STEP;
                    end

                    if (down) begin
                        if (dot_y + STEP > MAX_Y) down <= 1'b0;
                        else                      dot_y <= dot_y + STEP;
                    end
                    else begin
                        if (dot_y < STEP)         down <= 1'b1;
                        else                      dot_y <= dot_y - STEP;
                    end

                    // Timer: 0:00 is shown for one full second, then switch to the win screen
                    if (sec_tick) begin
                        if (time_bcd == 12'h000) mode     <= M_WON;
                        else                     time_bcd <= bcd_dec(time_bcd);
                    end
                end

                M_WON: begin
                    dot_x <= GOAL_X;                                // as if the players reached the goal
                    dot_y <= GOAL_Y;
                    if (sec_tick) begin
                        if (screen_cnt == SCREEN_SECS - 1) begin
                            screen_cnt <= 4'd0;
                            mode       <= M_LOST;
                        end
                        else
                            screen_cnt <= screen_cnt + 4'd1;
                    end
                end

                M_LOST: begin
                    time_bcd <= 12'h000;                            // as if the timer ran out
                    if (sec_tick) begin
                        if (screen_cnt == SCREEN_SECS - 1) begin
                            screen_cnt <= 4'd0;
                            mode       <= M_READY;
                        end
                        else
                            screen_cnt <= screen_cnt + 4'd1;
                    end
                end

                default: mode <= M_READY;
            endcase
        end
    end

    // ------------------------------------------------------------------
    // Test maze: 150 bytes, 5 bytes per row, MSB = leftmost tile.
    // Same data as hardcoded_maze in vga_maze and test_maze in moving_sprite_test.
    // ------------------------------------------------------------------
    localparam logic [7:0] test_maze [0:149] = '{
        8'hFF, 8'hFF, 8'hFF, 8'hFF, 8'hFF,  // Row  0
        8'h80, 8'h00, 8'h18, 8'h00, 8'h01,  // Row  1
        8'hBF, 8'h7F, 8'hDB, 8'hFE, 8'hDD,  // Row  2
        8'hA1, 8'h00, 8'h42, 8'h00, 8'h91,  // Row  3
        8'hAD, 8'hFF, 8'h6E, 8'hFF, 8'hB5,  // Row  4
        8'h8C, 8'h00, 8'h62, 8'h00, 8'h35,  // Row  5
        8'hEF, 8'hFF, 8'hFB, 8'hFF, 8'hF5,  // Row  6
        8'h88, 8'h00, 8'h08, 8'h00, 8'h05,  // Row  7
        8'hBB, 8'hFF, 8'hEF, 8'hFF, 8'hF5,  // Row  8
        8'hA2, 8'h00, 8'h28, 8'h00, 8'h11,  // Row  9
        8'hAE, 8'hFF, 8'hAB, 8'hFF, 8'hDD,  // Row 10
        8'hA0, 8'h80, 8'hA2, 8'h00, 8'h41,  // Row 11
        8'hBF, 8'hBE, 8'hBE, 8'hFF, 8'h7D,  // Row 12
        8'h80, 8'h22, 8'h20, 8'h81, 8'h05,  // Row 13
        8'hFF, 8'hEB, 8'hEF, 8'hBD, 8'hF5,  // Row 14
        8'h80, 8'h08, 8'h08, 8'h24, 8'h11,  // Row 15
        8'hBF, 8'hFF, 8'hFB, 8'hEF, 8'hDD,  // Row 16
        8'hA0, 8'h00, 8'h08, 8'h20, 8'h41,  // Row 17
        8'hAF, 8'hFF, 8'hEF, 8'hBF, 8'h7D,  // Row 18
        8'h88, 8'h00, 8'h20, 8'h81, 8'h05,  // Row 19
        8'hEB, 8'hFF, 8'hBE, 8'hFD, 8'hF5,  // Row 20
        8'h8A, 8'h00, 8'h82, 8'h04, 8'h11,  // Row 21
        8'hBA, 8'hFE, 8'hFB, 8'hF7, 8'hDD,  // Row 22
        8'h82, 8'h82, 8'h08, 8'h10, 8'h41,  // Row 23
        8'hBE, 8'hBB, 8'hEF, 8'hDF, 8'h7D,  // Row 24
        8'hA0, 8'hA8, 8'h20, 8'h41, 8'h05,  // Row 25
        8'hAF, 8'hAF, 8'hBF, 8'h7D, 8'hF5,  // Row 26
        8'h88, 8'h20, 8'h81, 8'h04, 8'h11,  // Row 27
        8'hEB, 8'hFE, 8'hBD, 8'hF7, 8'hD7,  // Row 28
        8'hFF, 8'hFF, 8'hFF, 8'hFF, 8'hF3   // Row 29 (bottom exit gap)
    };

    // ------------------------------------------------------------------
    // Fake MCU: SPI Mode 0 master (CPOL = 0, CPHA = 0)
    // SDI changes while SCK is low, fpga_spi samples on the rising edge.
    // ------------------------------------------------------------------
    localparam logic [7:0] CMD_MAZE  = 8'h01;
    localparam logic [7:0] CMD_STATE = 8'h02;
    localparam int         CS_HOLD   = 32;   // clks CS stays low after the last bit, so
                                             // fpga_spi_top grabs the last byte before CS
                                             // rising clears fpga_spi's latched_byte

    typedef enum logic [1:0] {IDLE, XFER, HOLD} spi_state_t;
    spi_state_t spi_state;

    logic [5:0]  div_cnt;      // counts clks within an SCK half period (also used for CS_HOLD)
    logic [2:0]  bit_cnt;      // bit within current byte
    logic [7:0]  byte_cnt;     // 0 = command byte, then payload bytes
    logic [7:0]  last_byte;    // byte_cnt of the final byte in this packet
    logic [7:0]  shreg;        // byte being shifted out, MSB first
    logic        maze_req;     // send the maze at the next frame_tick
    logic        sending_maze; // 1 = maze packet, 0 = game-state packet
    logic [47:0] state_word;   // live game state, in fpgaSendFrame() byte order
    logic [47:0] state_buf;    // snapshot taken when the packet starts, shifted out a byte at a time
    logic [7:0]  next_byte;

    assign state_word = {6'd0, dot_x,                   // bytes 0-1: dot_x
                         6'd0, dot_y,                   // bytes 2-3: dot_y
                         mode, 2'b00, time_bcd};        // bytes 4-5: {mode, 00, M} {SS}

    assign last_byte = sending_maze ? 8'd150 : 8'd6;

    // byte_cnt = packet byte just sent; maze byte n+1 is test_maze[n],
    // state bytes come off the top of state_buf
    assign next_byte = sending_maze ? ((byte_cnt < 8'd150) ? test_maze[byte_cnt] : 8'h00)
                                    : state_buf[47:40];

    always_ff @(posedge clk) begin
        if (~reset_n) begin
            spi_state    <= IDLE;
            spi_cs       <= 1'b1;
            spi_sck      <= 1'b0;
            spi_sdi      <= 1'b0;
            div_cnt      <= '0;
            bit_cnt      <= '0;
            byte_cnt     <= '0;
            shreg        <= '0;
            state_buf    <= '0;
            sending_maze <= 1'b0;
            maze_req     <= 1'b1;             // send the maze once, as soon as the PLL locks
        end
        else begin
            case (spi_state)
                IDLE: begin
                    spi_cs  <= 1'b1;
                    spi_sck <= 1'b0;
                    if (frame_tick) begin                  // start at the beginning of vblank
                        spi_cs   <= 1'b0;
                        div_cnt  <= '0;
                        bit_cnt  <= '0;
                        byte_cnt <= '0;
                        if (maze_req) begin                // first frame: maze
                            maze_req     <= 1'b0;
                            sending_maze <= 1'b1;
                            shreg        <= CMD_MAZE;
                            spi_sdi      <= CMD_MAZE[7];   // first bit valid before first rising edge
                        end
                        else begin                         // every other frame: game state
                            sending_maze <= 1'b0;
                            state_buf    <= state_word;
                            shreg        <= CMD_STATE;
                            spi_sdi      <= CMD_STATE[7];
                        end
                        spi_state <= XFER;
                    end
                end

                XFER: begin
                    if (div_cnt == SCK_HALF - 1) begin
                        div_cnt <= '0;
                        if (!spi_sck) begin
                            spi_sck <= 1'b1;                    // rising edge: FPGA samples SDI
                        end
                        else begin
                            spi_sck <= 1'b0;                    // falling edge: put out next bit
                            if (bit_cnt == 3'd7) begin
                                bit_cnt <= 3'd0;
                                if (byte_cnt == last_byte) begin // last byte of the packet done
                                    spi_sdi   <= 1'b0;
                                    spi_state <= HOLD;
                                end
                                else begin
                                    byte_cnt  <= byte_cnt + 8'd1;
                                    shreg     <= next_byte;
                                    spi_sdi   <= next_byte[7];
                                    state_buf <= {state_buf[39:0], 8'h00};
                                end
                            end
                            else begin
                                bit_cnt <= bit_cnt + 3'd1;
                                shreg   <= {shreg[6:0], 1'b0};
                                spi_sdi <= shreg[6];
                            end
                        end
                    end
                    else
                        div_cnt <= div_cnt + 6'd1;
                end

                HOLD: begin
                    if (div_cnt == CS_HOLD - 1) begin
                        div_cnt   <= '0;
                        spi_cs    <= 1'b1;
                        spi_state <= IDLE;
                    end
                    else
                        div_cnt <= div_cnt + 6'd1;
                end

                default: spi_state <= IDLE;
            endcase
        end
    end

endmodule