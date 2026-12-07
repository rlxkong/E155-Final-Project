// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 11/23/2026
// Summary: Looks up the maze tile under the current pixel and outputs 
//          whether it's a wall.
//          Tiles are 16x16 pixel. The maze is 39 tiles (624 px) wide and starts
//          MAZE_X0 = 8 px from the left edge, so it is centered with an 8 px margin
//          on each side (must match MAZE_X_OFFSET in walls.h on the MCU).

module vga_maze (
    input  logic        clk,           // 25.125 MHz pixel clock
    input  logic [9:0]  x,             // Current pixel X 
    input  logic [9:0]  y,             // Current pixel Y 
    // Interface to fpga_spi_top / fpga_maze_ram
    input  logic [7:0]  vga_rdata,     // 8 maze tiles from SPI Block RAM (1-cycle latency)
    output logic [7:0]  vga_raddr,     // Byte address (0..149)
    output logic        wall_on
);

    // create local variables with the 8px offset
    localparam logic [9:0] MAZE_X0 = 10'd8;     // left edge of the maze on screen
    localparam logic [9:0] MAZE_X1 = 10'd632;   // right edge: 8 + 39 tiles * 16 px

    // Prefetch 1 pixel ahead to compensate for Block RAM's 1-cycle read latency
    logic [9:0]  x_next, y_next;        // pixel one clk ahead
    logic [9:0]  mx;                    // x_next measure with the 8px offset
    logic        in_maze, in_maze_d;    // pixel is inside the maze area (and 1 clk later)
    logic [5:0]  tile_x;                // tile col (0-38)
    logic [4:0]  tile_y;                // tile row (0-29)
    logic [10:0] tile_idx;              // tile number (0-1199)
    logic [2:0]  bit_idx;               // tile's bit in the byte

    // RAM data comes back 1 clkl late, so address it with the next pixel
    assign x_next  = (x == 10'd799) ? 10'd0 : (x + 10'd1);
    assign y_next  = (x == 10'd799) ? ((y == 10'd524) ? 10'd0 : (y + 10'd1)) : y;
    assign in_maze  = (x_next >= MAZE_X0) && (x_next < MAZE_X1);   // inside the 624 px maze area
    assign mx       = x_next - MAZE_X0;
    assign tile_x   = in_maze ? mx[9:4] : 6'd0;        // 0..38 inside the maze
    assign tile_y   = y_next[8:4];                     // 0..29 during active display
    assign tile_idx = (tile_y * 11'd40) + {5'd0, tile_x};

    // Clamp address during vertical blanking (py >= 480) to stay within 0..149
    // Hold the address at 0
    assign vga_raddr = (tile_y < 5'd30) ? tile_idx[10:3] : 8'd0;

    //  1-cycle delay of the bit offset and the in-maze flag, to line up with RAM data

    always_ff @(posedge clk) begin
        bit_idx         <= tile_idx[2:0];
        in_maze_d       <= in_maze;
    end

    // MSB of each byte is the leftmost tile; side margins are never wall
    assign wall_on = in_maze_d & vga_rdata[3'd7 - bit_idx];
endmodule