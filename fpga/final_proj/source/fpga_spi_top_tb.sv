//	fpga_spi_top_tb.sv
//	Rebecca Kong
//	rkong@hmc.edu
//	12/10/2026
//
//	A testbench used to verify that fpga_spi_top receives the MCU's SPI packets correctly:
//	  command 0x02 + 6 bytes  -> game_state (dot X, dot Y, timer, mode)
//	  command 0x01 + 150 bytes -> maze block RAM, read back through vga_raddr / vga_rdata
//	The testbench acts as the MCU: SPI mode 0, MSB first, CS low for the whole packet,
//	with SCK much slower than the 25 MHz system clock (like the real 125 kHz link).

`timescale 1 ps/1 ps

module fpga_spi_top_tb();
  logic    		clk;
  logic    		sck, sdi, cs;
  logic    		sdo;
  logic  [7:0] 	vga_raddr;
  logic  [7:0] 	vga_rdata;
  logic  [47:0] game_state;


    fpga_spi_top dut (
		.clk(clk),
        .sck(sck),
		.sdi(sdi),
		.sdo(sdo),
		.cs(cs),
		.vga_raddr(vga_raddr),
		.vga_rdata(vga_rdata),
		.game_state(game_state)
    );


  // generate clock (40 ps period stands in for the 25 MHz pixel clock)
  always begin
      clk = 0; #20;
      clk = 1; #20;
  end

  // send one byte, MSB first, SPI mode 0: set sdi while sck is low, FPGA samples on the rising edge
  task spi_byte(input logic [7:0] data);
	for (int i = 7; i >= 0; i--) begin
		sdi = data[i];
		#400 sck = 1;
		#400 sck = 0;
	end
  endtask

  // CS low, give the FPGA time to see it, then start the packet
  task cs_start;
	cs = 0;
	#400;
  endtask

  // finish the packet like spi1_cs_high(): wait for the last bit to finish, then CS high
  task cs_end;
	#400 cs = 1;
	#800;
  endtask

  // read one maze RAM address (1 clock read latency)
  task ram_read(input logic [7:0] addr);
	vga_raddr = addr;
	@(posedge clk); @(posedge clk); #1;
  endtask

  initial begin
	// initialize
	cs = 1;
	sck = 0;
	sdi = 0;
	vga_raddr = 8'd0;
	#400

	// game state packet: x = 300 (0x012C), y = 200 (0x00C8), 0:59 left (0x59), min 0, mode 1
	cs_start;
	spi_byte(8'h02);
	spi_byte(8'h01); spi_byte(8'h2C);
	spi_byte(8'h00); spi_byte(8'hC8);
	spi_byte(8'h59);
	spi_byte(8'h01);
	cs_end;
	assert (game_state == 48'h012C_00C8_5901)
            $display("PASSED! game_state = %h after command 0x02 at time: %0t.", game_state, $time);
        else
            $error("FAILED! game_state = %h (expected 012c00c85901) at time: %0t.", game_state, $time);

	// maze packet: 150 bytes, byte i = 3*i + 7 (every address holds a different value)
	cs_start;
	spi_byte(8'h01);
	for (int i = 0; i < 150; i++) spi_byte(8'(3*i + 7));
	cs_end;

	// maze packet must not change game_state
	assert (game_state == 48'h012C_00C8_5901)
            $display("PASSED! The maze packet left game_state unchanged at time: %0t.", $time);
        else
            $error("FAILED! The maze packet changed game_state to %h at time: %0t.", game_state, $time);

	// read the maze RAM back: first, middle and last address
	ram_read(8'd0);
	assert (vga_rdata == 8'd7)
            $display("PASSED! Maze RAM address 0 = %0d at time: %0t.", vga_rdata, $time);
        else
            $error("FAILED! Maze RAM address 0 = %0d (expected 7) at time: %0t.", vga_rdata, $time);
	ram_read(8'd75);
	assert (vga_rdata == 8'd232)
            $display("PASSED! Maze RAM address 75 = %0d at time: %0t.", vga_rdata, $time);
        else
            $error("FAILED! Maze RAM address 75 = %0d (expected 232) at time: %0t.", vga_rdata, $time);
	ram_read(8'd149);
	assert (vga_rdata == 8'd198)
            $display("PASSED! Maze RAM address 149 = %0d at time: %0t.", vga_rdata, $time);
        else
            $error("FAILED! Maze RAM address 149 = %0d (expected 198) at time: %0t.", vga_rdata, $time);

	// second game state packet: byte counter must restart after CS goes high
	// x = 8, y = 64, 1:59 left (min 1, 0x59), mode 2
	cs_start;
	spi_byte(8'h02);
	spi_byte(8'h00); spi_byte(8'h08);
	spi_byte(8'h00); spi_byte(8'h40);
	spi_byte(8'h59);
	spi_byte(8'h12);
	cs_end;
	assert (game_state == 48'h0008_0040_5912)
            $display("PASSED! Second packet: game_state = %h at time: %0t.", game_state, $time);
        else
            $error("FAILED! Second packet: game_state = %h (expected 000800405912) at time: %0t.", game_state, $time);

	// the game state packet must not write the maze RAM
	ram_read(8'd0);
	assert (vga_rdata == 8'd7)
            $display("PASSED! The game state packet left the maze RAM unchanged at time: %0t.", $time);
        else
            $error("FAILED! Maze RAM address 0 changed to %0d at time: %0t.", vga_rdata, $time);

	// sdo is unused and should stay low
	assert (sdo == 0)
            $display("PASSED! sdo stays low at time: %0t.", $time);
        else
            $error("FAILED! sdo is not low at time: %0t.", $time);

    #100 $stop;
  end
endmodule