// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 11/20/2026
// Summary: Routes SPI packets to Maze Block RAM (cmd 0x01) or Game State (cmd 0x02)


module fpga_spi_top (
    input  logic        clk,       // 25.125 MHz PLL clock
    input  logic        sck,
    input  logic        sdi,
    output logic        sdo,
    input  logic        cs,
    // Interface to VGA Driver
    input  logic [7:0]  vga_raddr,
    output logic [7:0]  vga_rdata,
    output logic [47:0] game_state // 48-bit packet (dot X, dot Y, timer, flags)
);
    logic [7:0] rx_byte;
    logic       rx_valid, cs_active;

    logic        ram_we;
    logic [7:0]  ram_waddr;

    // instantiate SPI byte receiver
    fpga_spi spi_inst (
        .clk(clk), 
        .sck(sck), 
        .sdi(sdi), 
        .cs(cs), 
        .sdo(sdo),
        .rx_byte(rx_byte), 
        .rx_valid(rx_valid), 
        .cs_active(cs_active)
    );

    // instantiate packet parser (routes bytes
    // to the maze RAM or game_state)
    packet_parser parser (
        .clk(clk),
        .rx_byte(rx_byte),
        .rx_valid(rx_valid),
        .cs_active(cs_active),
        .ram_we(ram_we),
        .ram_waddr(ram_waddr),
        .game_state(game_state)
    );

    // instantiate maze RAM (written by SPI, read by VGA)
    fpga_maze_ram ram_inst (
        .clk(clk),
        .we(ram_we),
        .waddr(ram_waddr),
        .wdata(rx_byte),
        .raddr(vga_raddr),
        .rdata(vga_rdata)
    );

endmodule