//	vga_window_timing_tb.sv
//	Rebecca Kong
//	rkong@hmc.edu
//	12/10/2026
//
//	A testbench used to verify that vga_window_timing generates correct 640x480 @ 60 Hz
//	timing: x/y counting and wrapping, hsync/vsync pulse widths and positions, video_on,
//	and the 800 x 525 = 420,000 clock frame length.
//	hsync and vsync are registered, so they lag x/y by 1 clock:
//	hsync is low for x = 657..752 and vsync is low from (x=1, y=490) to (x=0, y=492).

`timescale 1 ps/1 ps

module vga_window_timing_tb();
  logic    		clk;
  logic    		reset_n;
  logic  [9:0] 	x, y;
  logic    		hsync, vsync;
  logic    		video_on;
  integer		clocks, hs_low, vs_low;
  logic  [9:0] 	old_y;


    vga_window_timing dut (
		.clk(clk),
        .reset_n(reset_n),
		.x(x),
		.y(y),
		.hsync(hsync),
		.vsync(vsync),
		.video_on(video_on)
    );


  // generate clock
  always begin
      clk = 0; #10;
      clk = 1; #10;
  end

  // wait for the next clock edge, then step 1 ps so outputs have settled
  task next_clk;
	@(posedge clk); #1;
  endtask

  initial begin
	// initialize
	reset_n = 0;
	#45

	// reset verification
	assert (x == 10'd0 && y == 10'd0)
            $display("PASSED! Reset holds x = 0, y = 0 at time: %0t.", $time);
        else
            $error("FAILED! Reset does not hold x, y at 0 at time: %0t.", $time);
	reset_n = 1;

	// one full line (800 clocks): hsync should be low for exactly 96 of them
	hs_low = 0;
	repeat (800) begin
		next_clk;
		if (!hsync) hs_low = hs_low + 1;
	end
	assert (hs_low == 96)
            $display("PASSED! hsync is low for 96 clocks per line at time: %0t.", $time);
        else
            $error("FAILED! hsync is low for %0d clocks per line (expected 96) at time: %0t.", hs_low, $time);

	// hsync falls one clock after x = 656 (registered)
	while (!(x == 10'd656)) next_clk;
	assert (hsync == 1)
            $display("PASSED! hsync is still high at x = 656 at time: %0t.", $time);
        else
            $error("FAILED! hsync went low too early at time: %0t.", $time);
	next_clk;
	assert (hsync == 0)
            $display("PASSED! hsync goes low at x = 657 at time: %0t.", $time);
        else
            $error("FAILED! hsync is not low at x = 657 at time: %0t.", $time);

	// hsync rises one clock after x = 752
	while (!(x == 10'd752)) next_clk;
	assert (hsync == 0)
            $display("PASSED! hsync is still low at x = 752 at time: %0t.", $time);
        else
            $error("FAILED! hsync went high too early at time: %0t.", $time);
	next_clk;
	assert (hsync == 1)
            $display("PASSED! hsync goes high at x = 753 at time: %0t.", $time);
        else
            $error("FAILED! hsync is not high at x = 753 at time: %0t.", $time);

	// x wraps from 799 to 0 and y increments
	while (!(x == 10'd799)) next_clk;
	old_y = y;
	next_clk;
	assert (x == 10'd0 && y == old_y + 10'd1)
            $display("PASSED! x wraps 799 -> 0 and y increments at time: %0t.", $time);
        else
            $error("FAILED! x/y do not wrap correctly at time: %0t.", $time);

	// video_on is high for x < 640 and low from x = 640
	while (!(x == 10'd639)) next_clk;
	assert (video_on == 1)
            $display("PASSED! video_on is high at x = 639 at time: %0t.", $time);
        else
            $error("FAILED! video_on is low inside the visible area at time: %0t.", $time);
	next_clk;
	assert (video_on == 0)
            $display("PASSED! video_on is low at x = 640 at time: %0t.", $time);
        else
            $error("FAILED! video_on is high in horizontal blanking at time: %0t.", $time);

	// video_on is high on line 479 and low from line 480
	while (!(x == 10'd0 && y == 10'd479)) next_clk;
	assert (video_on == 1)
            $display("PASSED! video_on is high on line 479 at time: %0t.", $time);
        else
            $error("FAILED! video_on is low on the last visible line at time: %0t.", $time);
	while (!(x == 10'd0 && y == 10'd480)) next_clk;
	assert (video_on == 0)
            $display("PASSED! video_on is low on line 480 at time: %0t.", $time);
        else
            $error("FAILED! video_on is high in vertical blanking at time: %0t.", $time);

	// vsync falls one clock after line 490 starts
	while (!(x == 10'd0 && y == 10'd490)) next_clk;
	assert (vsync == 1)
            $display("PASSED! vsync is still high at (0, 490) at time: %0t.", $time);
        else
            $error("FAILED! vsync went low too early at time: %0t.", $time);
	next_clk;
	assert (vsync == 0)
            $display("PASSED! vsync goes low at (1, 490) at time: %0t.", $time);
        else
            $error("FAILED! vsync is not low at (1, 490) at time: %0t.", $time);

	// y wraps from 524 to 0
	while (!(x == 10'd799 && y == 10'd524)) next_clk;
	next_clk;
	assert (x == 10'd0 && y == 10'd0)
            $display("PASSED! y wraps 524 -> 0 at time: %0t.", $time);
        else
            $error("FAILED! y does not wrap at the end of the frame at time: %0t.", $time);

	// one full frame: 800 x 525 = 420,000 clocks, vsync low for 2 lines = 1,600 clocks
	clocks = 0;
	vs_low = 0;
	do begin
		next_clk;
		clocks = clocks + 1;
		if (!vsync) vs_low = vs_low + 1;
	end while (!(x == 10'd0 && y == 10'd0));
	assert (clocks == 420000)
            $display("PASSED! One frame is 420000 clocks (59.8 Hz at 25.125 MHz) at time: %0t.", $time);
        else
            $error("FAILED! One frame is %0d clocks (expected 420000) at time: %0t.", clocks, $time);
	assert (vs_low == 1600)
            $display("PASSED! vsync is low for 2 lines (1600 clocks) per frame at time: %0t.", $time);
        else
            $error("FAILED! vsync is low for %0d clocks (expected 1600) at time: %0t.", vs_low, $time);

	// reset in the middle of a frame
	while (!(y == 10'd100)) next_clk;
	reset_n = 0;
	next_clk;
	assert (x == 10'd0 && y == 10'd0)
            $display("PASSED! Reset mid-frame returns x, y to 0 at time: %0t.", $time);
        else
            $error("FAILED! Reset mid-frame does not clear x, y at time: %0t.", $time);

    #100 $stop;
  end
endmodule