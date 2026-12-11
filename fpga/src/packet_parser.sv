// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Summary: Parses SPI packets. Byte 0 is the command. Command 0x01 writes
//          150 maze bytes to Block RAM; command 0x02 latches a 48-bit game state.

module packet_parser (
    input  logic        clk,
    input  logic [7:0]  rx_byte,
    input  logic        rx_valid,
    input  logic        cs_active,
    output logic        ram_we,
    output logic [7:0]  ram_waddr,
    output logic [47:0] game_state
);
    logic [7:0]  cmd;          // packet header
    logic [7:0]  byte_idx;     // bytes received in this packet
    logic [47:0] state_buf;    // game state being shifted in
    logic [47:0] state_next;   // state_buf with rx_byte shifted in

    assign state_next = {state_buf[39:0], rx_byte};

    always_ff @(posedge clk) begin
        ram_we <= 1'b0;

        if (!cs_active) begin
            byte_idx <= 8'd0;
            cmd      <= 8'd0;
        end
        else if (rx_valid) begin
            if (byte_idx == 8'd0) begin
                cmd <= rx_byte;
            end
            else if (cmd == 8'h01 && byte_idx <= 8'd150) begin
                ram_we    <= 1'b1;
                ram_waddr <= byte_idx - 8'd1;
            end
            else if (cmd == 8'h02 && byte_idx <= 8'd6) begin
                state_buf <= state_next;
                if (byte_idx == 8'd6)
                    game_state <= state_next;
            end
            byte_idx <= byte_idx + 8'd1;
        end
    end

endmodule