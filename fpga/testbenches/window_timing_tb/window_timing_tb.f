-L work
-reflib pmi_work
-reflib ovi_ice40up


"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/clk_divider.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_top.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_window_timing.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/pll_25/rtl/pll_25.v" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_countdown.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_digit_display.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_player.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_renderer.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/fpga_maze_ram.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/fpga_spi.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/fpga_spi_top.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_maze.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_game_end.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_test.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_test_top.sv" 
"C:/Users/rkong/Documents/GitHub/E155-Final-Project/fpga/final_proj/source/vga_window_timing_tb.sv" 
-sv
-optionset VOPTDEBUG
+noacc+pmi_work.*
+noacc+ovi_ice40up.*

-vopt.options
  -suppress vopt-7033
-end

-gui
-top vga_window_timing_tb
-vsim.options
  -suppress vsim-7033,vsim-8630,3009,3389
-end

-do "view wave"
-do "add wave /*"
-do "run -all"
