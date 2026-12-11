// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 12/11/2026
// Summary: HUD left and center (the countdown is on the right, vga_countdown.sv):
//            left:   "<heart> x N"  lives left, or "<heart> x <infinity>" in casual mode (lives = 7)
//            center: "L n"          the level being played / picked in the menu
//          Same 20x32 px digits and the same y = 8..39 as the countdown, inside the 48 px HUD.
//
//            heart     x   8..43, y  8..39   (9 x 8 bitmap, each bit a 4 x 4 px block)
//            "x"       x  50..61, y 18..29   (12 x 12 px, two 3 px wide diagonal strokes)
//            lives     x  68..87, y  8..39   (digit)  or  infinity  x 68..99, y 16..31
//            "L"       x 297..316            level  x 323..342   (pair centered on x = 320)

module vga_lives (
    input  logic [9:0] x,
    input  logic [9:0] y,
    input  logic [2:0] lives,           // 0-6 = lives left, 7 = casual (infinite)
    input  logic [2:0] level,           // level number shown after the "L" (1-5)
    output logic       heart_on,        // heart pixel            (draw red)
    output logic       text_on          // "x", number, infinity, "L n" pixel (draw white)
);

    localparam logic [9:0] Y0 = 10'd8;          // top of the digits, same as vga_countdown
    localparam logic [9:0] W  = 10'd20;         // digit size, same as vga_countdown
    localparam logic [9:0] H  = 10'd32;
    localparam logic [9:0] T  = 10'd4;

    // ---------------- Heart: 9 x 8 bitmap, scaled 4x -> 36 x 32 px ----------------
    localparam logic [9:0] HX = 10'd8;

    logic [9:0] hdx, hdy;               // pixel offset inside the heart box
    logic       in_heart;
    logic [3:0] hcol;                   // bitmap column (0-8) = hdx / 4
    logic [2:0] hrow;                   // bitmap row    (0-7) = hdy / 4
    logic [8:0] hbits;                  // one bitmap row, MSB = leftmost

    assign hdx      = x - HX;           // wraps to a huge number left of the box -> outside
    assign hdy      = y - Y0;
    assign in_heart = (hdx < 10'd36) && (hdy < 10'd32);
    assign hcol     = hdx[5:2];
    assign hrow     = hdy[4:2];

    always_comb begin
        case (hrow)
            3'd0: hbits = 9'b011000110;  // .XX...XX.
            3'd1: hbits = 9'b111101111;  // XXXX.XXXX
            3'd2: hbits = 9'b111111111;  // XXXXXXXXX
            3'd3: hbits = 9'b111111111;  // XXXXXXXXX
            3'd4: hbits = 9'b011111110;  // .XXXXXXX.
            3'd5: hbits = 9'b001111100;  // ..XXXXX..
            3'd6: hbits = 9'b000111000;  // ...XXX...
            3'd7: hbits = 9'b000010000;  // ....X....
        endcase
    end

    assign heart_on = in_heart && hbits[4'd8 - hcol];

    // ---------------- "x": 12 x 12 px, on near either diagonal ----------------
    localparam logic [9:0] XX = 10'd50;
    localparam logic [9:0] XY = 10'd18;

    logic [9:0] xdx, xdy;
    logic       in_x, x_on;
    logic [3:0] dx, dy;                 // 0-11 inside the box
    logic [3:0] xdiff;                  // |dx - dy|
    logic [4:0] xsum;                   // dx + dy

    assign xdx   = x - XX;
    assign xdy   = y - XY;
    assign in_x  = (xdx < 10'd12) && (xdy < 10'd12);
    assign dx    = xdx[3:0];
    assign dy    = xdy[3:0];
    assign xdiff = (dx > dy) ? (dx - dy) : (dy - dx);
    assign xsum  = {1'b0, dx} + {1'b0, dy};
    // "\" stroke: |dx - dy| <= 1      "/" stroke: |dx + dy - 11| <= 1
    assign x_on  = in_x && ((xdiff <= 4'd1) || ((xsum >= 5'd10) && (xsum <= 5'd12)));

    // ---------------- Lives: a digit, or an infinity sign in casual mode ----------------
    localparam logic [9:0] NX = 10'd68;         // lives digit / infinity left edge
    localparam logic [9:0] IY = 10'd16;         // infinity top (16 px tall, centered on the digit)

    logic        casual;
    logic        lives_digit_on;
    logic [9:0]  idx, idy;
    logic        in_inf, inf_on;
    logic [3:0]  icol;                  // bitmap column (0-15) = idx / 2
    logic [2:0]  irow;                  // bitmap row    (0-7)  = idy / 2
    logic [15:0] ibits;                 // one bitmap row, MSB = leftmost

    assign casual = (lives == 3'd7);

    vga_digit_display #(.X0(NX), .Y0(Y0), .W(W), .H(H), .T(T)) u_lives (
        .x(x), .y(y), .digit({1'b0, lives}), .pixel_on(lives_digit_on)
    );

    // Infinity: 16 x 8 bitmap, scaled 2x -> 32 x 16 px, 4 px strokes like the digits
    assign idx    = x - NX;
    assign idy    = y - IY;
    assign in_inf = (idx < 10'd32) && (idy < 10'd16);
    assign icol   = idx[4:1];
    assign irow   = idy[3:1];

    always_comb begin
        case (irow)
            3'd0: ibits = 16'b0111100000011110;
            3'd1: ibits = 16'b1111110000111111;
            3'd2: ibits = 16'b1100111001110011;
            3'd3: ibits = 16'b1100011111100011;
            3'd4: ibits = 16'b1100011111100011;
            3'd5: ibits = 16'b1100111001110011;
            3'd6: ibits = 16'b1111110000111111;
            3'd7: ibits = 16'b0111100000011110;
        endcase
    end

    assign inf_on = in_inf && ibits[4'd15 - icol];

    // ---------------- "L n", centered on x = 320 ----------------
    logic l_on, level_on;

    vga_digit_display #(.X0(10'd297), .Y0(Y0), .W(W), .H(H), .T(T)) u_L (
        .x(x), .y(y), .digit(4'hA), .pixel_on(l_on)                   // 4'hA draws "L"
    );
    vga_digit_display #(.X0(10'd323), .Y0(Y0), .W(W), .H(H), .T(T)) u_level (
        .x(x), .y(y), .digit({1'b0, level}), .pixel_on(level_on)
    );

    assign text_on = x_on | (casual ? inf_on : lives_digit_on) | l_on | level_on;

endmodule