// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 11/16/2026
// Summary: Combines the maze, player, countdown, lives and level into the color of the 
//			current pixel, with the goal tile highlighted yellow. win and lose
//			messages once the game ends.


module vga_renderer(
	input  logic        clk,					// pixel clock (needed by vga_maze's synchronous read)
    input  logic [9:0]  x, y,
	input  logic 	    video_on,				// on in visible area frame
	input  logic [9:0]  player_x, player_y, 	// sprite position
	input  logic [11:0] time_left, 				// gives the time left in countdown m:ss
	input  logic [1:0]  game_mode,				// 0 = playing, 1 = won, 2 = lost, 3 = menu
	input  logic [2:0]  lives,					// 0-6 = lives left, 7 = casual (infinity sign)
	input  logic [2:0]  level,					// level number shown in the HUD (1-5)
	// Maze Block RAM interface (fpga_spi_top)
	input  logic [7:0]  vga_rdata,
	output logic [7:0]  vga_raddr,
    output logic 	    r, g, b
);

    // Goal tile, in maze tiles. Must match GOAL_COL / GOAL_ROW in walls.h on the MCU.
    // The maze starts MAZE_X0 = 8 px from the left edge (MAZE_X_OFFSET in walls.h).
    localparam logic [5:0] GOAL_COL = 6'd38;
    localparam logic [5:0] GOAL_ROW = 6'd28;
    localparam logic [9:0] MAZE_X0  = 10'd8;

	logic		player_on, timer_on, wall_on, goal_on;
	logic 		msg_box_on, msg_border_on, msg_text_on;	//end-of-game message
	logic		lives_heart_on, hud_text_on;			// HUD lives and level
	logic [9:0] mx;						// x measured from the maze's left edge
	logic [2:0] color;					// {r, g, b}
	logic [3:0] min, t_sec, o_sec;
	
	// Frame copies of the game state (anti-tearing)
	logic [9:0]  frame_px, frame_py;
	logic [11:0] frame_time;
	logic [1:0]  frame_mode;
	logic [2:0]  frame_lives, frame_level;

	// Copy the inputs once per frame, on the first pixel of vertical blanking (line 480).
	// Nothing visible is drawn then, so the whole next frame uses one dot position,
	// timer and mode, and nothing tears.
	always_ff @(posedge clk) begin
		if (x == 10'd0 && y == 10'd480) begin
			frame_px    <= player_x;
			frame_py    <= player_y;
			frame_time  <= time_left;
			frame_mode  <= game_mode;
			frame_lives <= lives;
			frame_level <= level;
		end
	end
	
	assign {min, t_sec, o_sec} = frame_time;
	
	vga_maze maze(
		.clk(clk),
		.x(x),
		.y(y),
		.vga_raddr(vga_raddr),
		.vga_rdata(vga_rdata),
		.wall_on(wall_on)
	);
	
	vga_player dot(
		.x(x), 
		.y(y),
		.player_x(frame_px),
		.player_y(frame_py),
		.player_on(player_on)
	);
	
	vga_countdown timer(
		.x(x),
		.y(y),
		.min(min),
		.sec_tens(t_sec),
		.sec_ones(o_sec),
		.countdown(timer_on)
	);
	
	// "<heart> x N" on the left of the HUD, "L n" in the middle
	vga_lives hud(
		.x(x),
		.y(y),
		.lives(frame_lives),
		.level(frame_level),
		.heart_on(lives_heart_on),
		.text_on(hud_text_on)
	);
	
	vga_game_end message(
		.x(x),
		.y(y),
		.game_mode(frame_mode),
		.box_on(msg_box_on),
		.border_on(msg_border_on),
		.text_on(msg_text_on)
	);
	
	// Goal tile: mx[9:4] and y[9:4] are the maze tile column and row of this pixel (pixel / 16)
    assign mx      = x - MAZE_X0;
    assign goal_on = (x >= MAZE_X0) && (mx[9:4] == GOAL_COL) && (y[9:4] == GOAL_ROW);


	// determines priority of what is drawn
	always_comb begin
		if		(!video_on) 	color = 3'b000;		// blanking
		else if	(timer_on)		color = 3'b111;		// timer on top (white)
		else if (hud_text_on)	color = 3'b111;		// HUD "x", lives / infinity, "L n" (white)
		else if (lives_heart_on) color = 3'b100;	// HUD heart (red)
		else if (msg_text_on)   color = (frame_mode == 2'd1) ? 3'b010 : 3'b100; 	// green win, red lose
		else if (msg_border_on)	color = 3'b111;		// white message box border
		else if (msg_box_on)    color = 3'b000;		// text background box
		else if (player_on)		color = 3'b100;		// player dot
		else if (goal_on)		color = 3'b110;		// goal tile
		else if (wall_on)		color = 3'b111;		// maze walls
		else					color = 3'b000;	// black corridor
	end
	
	// Register the color pins. The pins only change on a clock edge, so the comparators' brief 
	// wrong values (e.g. when x rolls 511 -> 512) never reach the monitor. This delays color by 1 clock; 
	// vga_window_timing delays hsync/vsync by 1 clock to match.
	always_ff @(posedge clk) begin
		{r, g, b} <= color;
	end
	
endmodule