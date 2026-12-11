// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 11/8/2026
// Summary: Top level module for VGA. Generates the pixel clock, runs the timing,
//          receives the maze and game state from the MCU over SPI, and drives
//          the VGA connector pins.
//
//          game_state[47:0] from fpga_spi_top (SPI command 0x02, 6 bytes, MSB first):
//            [47:45] level number (1-5)     [41:32] dot_x (top-left pixel of the dot)
//            [31:16] dot_y
//            [15:8]  {sec_tens, sec_ones}   (BCD)
//            [7:0]   {lives[2:0], 1'b0, min[1:0], mode[1:0]}
//                    lives: 0-6 = lives left, 7 = casual (infinity sign)
//                    mode:  0 = playing, 1 = won, 2 = lost, 3 = menu
//          This matches fpga_send_game_state() in fpga.c on the MCU.

module vga_top(
    input logic clk_12mhz,
    input logic reset_n,
	input logic spi_sck,
	input logic spi_sdi,
	input logic spi_cs,
	output logic spi_sdo,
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
	logic [1:0]  game_mode; 		// 0 = playing, 1 = won, 2 = lost, 3 = menu
	logic [2:0]  lives;				// 0-6 = lives left, 7 = casual (infinite)
	logic [2:0]  level;				// level number shown in the HUD (1-5)
	
	// SPI testing signals 
	logic [7:0]  vga_raddr, vga_rdata;
	// {level, 000, dot_x[9:0], dot_y[15:0], {sec_tens, sec_ones}, {lives, 0, min, mode}}
	// x_dot and y_dot need two bytes because mcu sends two for the 10 bit positions
	logic [47:0] game_state;
	
    // instantiate pixel clock (25Mhz)
    clk_divider pll(
        .clk_12mhz(clk_12mhz),
        .clk_25mhz(clk_pixel),
        .locked(locked)
    );

    assign timing_reset = reset_n & locked;

	// instantiate spi reciever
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

    // instantiate pixel coordinates of scan
    vga_window_timing timing(
        .clk(clk_pixel),
        .reset_n(timing_reset),
        .x(x),
        .y(y),
        .hsync(hs),
        .vsync(vs),
        .video_on(video_on)
    );
		
	// instantiate color logic module
	vga_renderer driver(
		.clk(clk_pixel),
		.x(x),
		.y(y),
		.video_on(video_on),
		.player_x(player_posx),
		.player_y(player_posy),
		.time_left(countdown),
		.game_mode(game_mode),
		.lives(lives),
		.level(level),
		.vga_raddr(vga_raddr),
		.vga_rdata(vga_rdata),
		.r(r),
		.g(g),
		.b(b)
	);
	
	// assign hsync and vsync
	assign hsync = hs;
	assign vsync = vs;

	// unpack the game state sent by the MCU
    assign player_posx = game_state[41:32];                    // 10 bits is enough for 0..639
    assign player_posy = game_state[25:16];                    // 0..479
    assign countdown   = {2'b00, game_state[3:2], game_state[15:8]};  // {min, sec_tens, sec_ones}; min is 0-3
    assign game_mode   = game_state[1:0];                      // 0 = playing, 1 = won, 2 = lost, 3 = menu
    assign lives       = game_state[7:5];                      // 0-6 = lives left, 7 = casual
    assign level       = game_state[47:45];                    // 1-5
	

endmodule