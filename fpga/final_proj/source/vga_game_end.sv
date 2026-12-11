// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 12/6/2026
// Summary: Draws the end-of-game message in a box in the middle of the maze:
//            game_mode = 1 (won)  -> "YOU WIN"
//            game_mode = 2 (lost) -> "YOU LOSE"
//          The MCU decides the mode (game_end.c) and sends it in every game-state packet.
//
//          Letters are a 5x7 pixel font scaled up 8x (40 x 56 px each). Every letter sits
//          in a 64 x 64 px cell (5 font columns + 3 blank, 7 rows + 1 blank), so the letter
//          and the pixel inside it come straight from the bits of the position:
//            letter number = rx[8:6], font column = rx[5:3], font row = ry[5:3]
//
//          Box: x = 56..583, y = 216..311 (528 x 96 px, centered in the maze area below the HUD)
//          Text: 56 px tall at y = 236..291; "YOU LOSE" is 488 px wide, "YOU WIN" 424 px,
//                each centered in the box.

module vga_game_end(
    input  logic [9:0] x, y,
    input  logic [1:0] game_mode,     // 0 = playing, 1 = won, 2 = lost
    output logic       box_on,        // pixel is inside the message box (fill)
    output logic       border_on,     // pixel is on the box's 4 px border
    output logic       text_on        // pixel is part of a letter
);

    localparam logic [1:0] MODE_WON  = 2'd1;
    localparam logic [1:0] MODE_LOST = 2'd2;

    localparam logic [9:0] BOX_X0  = 10'd56;
    localparam logic [9:0] BOX_X1  = 10'd584;   // one past the right edge
    localparam logic [9:0] BOX_Y0  = 10'd216;
    localparam logic [9:0] BOX_Y1  = 10'd312;   // one past the bottom edge
    localparam logic [9:0] BORDER  = 10'd4;
    localparam logic [9:0] TEXT_Y0 = 10'd236;

    // Font character codes
    localparam logic [3:0] C_SPACE = 4'd0, C_Y = 4'd1, C_O = 4'd2, C_U = 4'd3, C_W = 4'd4,
                           C_I = 4'd5, C_N = 4'd6, C_L = 4'd7, C_S = 4'd8, C_E = 4'd9;

    logic       show;                 // a message is on screen
    logic [9:0] text_x0;              // left edge of the text
    logic [9:0] rx, ry;               // pixel position measured from the top-left of the text
    logic       in_text_area;
    logic [2:0] letter;               // which letter (0..7)
    logic [2:0] fcol, frow;           // font column (0..7) and row (0..7) inside the letter cell
    logic [3:0] ch;                   // character code of this letter
    logic [4:0] font_row;             // 5 pixels of the current font row, MSB = leftmost

    assign show    = (game_mode == MODE_WON) || (game_mode == MODE_LOST);
    assign text_x0 = (game_mode == MODE_WON) ? 10'd108 : 10'd76;   // centers each message in the box

    assign rx = x - text_x0;          // wraps to a huge number left of the text -> outside
    assign ry = y - TEXT_Y0;
    assign in_text_area = show && (x >= text_x0) && (rx < 10'd512) &&
                          (y >= TEXT_Y0) && (ry < 10'd64);
	// gives letter 0-7 based on ch
    assign letter = rx[8:6];          // 64 px per letter cell
    assign fcol   = rx[5:3];          // 8 px per font pixel
    assign frow   = ry[5:3];

    // Which character is in each of the 8 letter slots
    always_comb begin
        if (game_mode == MODE_WON) begin
            case (letter)                       // "YOU WIN "
                3'd0: ch = C_Y;  
				3'd1: ch = C_O;  
				3'd2: ch = C_U;  
				3'd3: ch = C_SPACE;
                3'd4: ch = C_W;  
				3'd5: ch = C_I;  
				3'd6: ch = C_N;  
				default: ch = C_SPACE;
            endcase
        end
        else begin
            case (letter)                       // "YOU LOSE"
                3'd0: ch = C_Y;  
				3'd1: ch = C_O;  
				3'd2: ch = C_U;  
				3'd3: ch = C_SPACE;
                3'd4: ch = C_L;  
				3'd5: ch = C_O;  
				3'd6: ch = C_S;  
				default: ch = C_E;
            endcase
        end
    end

    // 5x7 font: one 5-bit row per (character, row); rows 7 is blank (spacing)
    always_comb begin
        font_row = 5'b00000;
        case (ch)
            C_Y: case (frow)
                     3'd0: font_row = 5'b10001; 
					 3'd1: font_row = 5'b10001; 
					 3'd2: font_row = 5'b01010;
                     3'd3: font_row = 5'b00100; 
					 3'd4: font_row = 5'b00100; 
					 3'd5: font_row = 5'b00100;
                     3'd6: font_row = 5'b00100; 
					 default: font_row = 5'b00000;
                 endcase
            C_O: case (frow)
                     3'd0: font_row = 5'b01110; 
					 3'd1: font_row = 5'b10001; 
					 3'd2: font_row = 5'b10001;
                     3'd3: font_row = 5'b10001; 
					 3'd4: font_row = 5'b10001; 
					 3'd5: font_row = 5'b10001;
                     3'd6: font_row = 5'b01110; 
					 default: font_row = 5'b00000;
                 endcase
            C_U: case (frow)
                     3'd0: font_row = 5'b10001; 
					 3'd1: font_row = 5'b10001; 
					 3'd2: font_row = 5'b10001;
                     3'd3: font_row = 5'b10001; 
					 3'd4: font_row = 5'b10001; 
					 3'd5: font_row = 5'b10001;
                     3'd6: font_row = 5'b01110; 
					 default: font_row = 5'b00000;
                 endcase
            C_W: case (frow)
                     3'd0: font_row = 5'b10001; 
					 3'd1: font_row = 5'b10001; 
					 3'd2: font_row = 5'b10001;
                     3'd3: font_row = 5'b10101; 
					 3'd4: font_row = 5'b10101; 
					 3'd5: font_row = 5'b10101;
                     3'd6: font_row = 5'b01010; 
					 default: font_row = 5'b00000;
                 endcase
            C_I: case (frow)
                     3'd0: font_row = 5'b01110; 
					 3'd1: font_row = 5'b00100; 
					 3'd2: font_row = 5'b00100;
                     3'd3: font_row = 5'b00100; 
					 3'd4: font_row = 5'b00100; 
					 3'd5: font_row = 5'b00100;
                     3'd6: font_row = 5'b01110; 
					 default: font_row = 5'b00000;
                 endcase
            C_N: case (frow)
                     3'd0: font_row = 5'b10001; 
					 3'd1: font_row = 5'b11001; 
					 3'd2: font_row = 5'b10101;
                     3'd3: font_row = 5'b10011; 
					 3'd4: font_row = 5'b10001; 
					 3'd5: font_row = 5'b10001;
                     3'd6: font_row = 5'b10001; 
					 default: font_row = 5'b00000;
                 endcase
            C_L: case (frow)
                     3'd0: font_row = 5'b10000; 
					 3'd1: font_row = 5'b10000; 
					 3'd2: font_row = 5'b10000;
                     3'd3: font_row = 5'b10000; 
					 3'd4: font_row = 5'b10000; 
					 3'd5: font_row = 5'b10000;
                     3'd6: font_row = 5'b11111; 
					 default: font_row = 5'b00000;
                 endcase
            C_S: case (frow)
                     3'd0: font_row = 5'b01111; 
					 3'd1: font_row = 5'b10000; 
					 3'd2: font_row = 5'b10000;
                     3'd3: font_row = 5'b01110; 
					 3'd4: font_row = 5'b00001; 
					 3'd5: font_row = 5'b00001;
                     3'd6: font_row = 5'b11110; 
					 default: font_row = 5'b00000;
                 endcase
            C_E: case (frow)
                     3'd0: font_row = 5'b11111; 
					 3'd1: font_row = 5'b10000; 
					 3'd2: font_row = 5'b10000;
                     3'd3: font_row = 5'b11110; 
					 3'd4: font_row = 5'b10000; 
					 3'd5: font_row = 5'b10000;
                     3'd6: font_row = 5'b11111; 
					 default: font_row = 5'b00000;
                 endcase
            default: font_row = 5'b00000;            // space
        endcase
    end

    // Font columns 0-4 are the letter, 5-7 are the gap before the next letter
    assign text_on = in_text_area && (fcol < 3'd5) && font_row[3'd4 - fcol];

    assign box_on    = show && (x >= BOX_X0) && (x < BOX_X1) && (y >= BOX_Y0) && (y < BOX_Y1);
    assign border_on = box_on && ((x < BOX_X0 + BORDER) || (x >= BOX_X1 - BORDER) ||
                                  (y < BOX_Y0 + BORDER) || (y >= BOX_Y1 - BORDER));

endmodule