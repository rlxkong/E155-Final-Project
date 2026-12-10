// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Summary: Connects the SPI receiver, packet parser, and maze Block RAM.

module fpga_spi_top (
    input  logic        clk,        // 25.125 MHz PLL clock
    input  logic        sck,
    input  logic        sdi,
    output logic        sdo,
    input  logic        cs,
    input  logic [7:0]  vga_raddr,
    output logic [7:0]  vga_rdata,
    output logic [47:0] game_state
);
    logic [7:0] rx_byte, ram_waddr;
    logic       rx_valid, cs_active, ram_we;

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

    packet_parser parser (
        .clk(clk),
        .rx_byte(rx_byte),
        .rx_valid(rx_valid),
        .cs_active(cs_active),
        .ram_we(ram_we),
        .ram_waddr(ram_waddr),
        .game_state(game_state)
    );

    fpga_maze_ram ram_inst (
        .clk(clk),
        .we(ram_we),
        .waddr(ram_waddr),
        .wdata(rx_byte),
        .raddr(vga_raddr),
        .rdata(vga_rdata)
    );

endmodule