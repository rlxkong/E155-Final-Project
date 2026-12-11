// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 11/16/2026
// Summary: Generates M:SS countdown at the right end of the 48 px HUD strip
//          at the top of the screen (the maze starts at y = 48).
//          Digits are 20x32 px with 4 px strokes, at y = 8..39 (centered in the strip);
//          the timer's right edge lines up with the maze's right edge (x = 631).

module vga_countdown(
    input  logic [9:0] x,
    input  logic [9:0] y,
    input  logic [3:0] min,       // Minutes digit (0-9)
    input  logic [3:0] sec_tens,  // Seconds tens digit (0-5)
    input  logic [3:0] sec_ones,  // Seconds ones digit (0-9)
    output logic       countdown  // 1 when (x, y) is part of any digit or colon
);

    localparam logic [9:0] Y0 = 10'd8;  // Top margin: (48 - 32) / 2 = 8, centered in the HUD
    localparam logic [9:0] W  = 10'd20; // digit width
    localparam logic [9:0] H  = 10'd32; // digit height
    localparam logic [9:0] T  = 10'd4;  // stroke thickness

    logic min_on, sec_tens_on, sec_ones_on, colon_on;

    // 3 digits, right-aligned with the maze (8 px margin), 8 px gaps between the seconds digits
    vga_digit_display #(.X0(10'd546), .Y0(Y0), .W(W), .H(H), .T(T)) u_min      (.x(x), .y(y), .digit(min),      .pixel_on(min_on));
    vga_digit_display #(.X0(10'd584), .Y0(Y0), .W(W), .H(H), .T(T)) u_sec_tens (.x(x), .y(y), .digit(sec_tens), .pixel_on(sec_tens_on));
    vga_digit_display #(.X0(10'd612), .Y0(Y0), .W(W), .H(H), .T(T)) u_sec_ones (.x(x), .y(y), .digit(sec_ones), .pixel_on(sec_ones_on));

    // Colon: two 4x4 dots centered between the minutes and the seconds,
    // at 1/3 and 2/3 of the digit height
    assign colon_on = (x >= 10'd573) && (x < 10'd577) &&
                      (((y >= Y0 + 10'd9)  && (y < Y0 + 10'd13)) ||
                       ((y >= Y0 + 10'd19) && (y < Y0 + 10'd23)));

    assign countdown = min_on | colon_on | sec_tens_on | sec_ones_on;

endmodule


