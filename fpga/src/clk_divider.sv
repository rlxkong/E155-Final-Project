// Emily Ing & Rebecca Kong
// eing@g.hmc.edu & rkong@g.hmc.edu
// Date of creation: 11/8/2026
// Summary: Clock divider for the crystal clock.

module clk_divider (
    input  logic clk_12mhz,   // 12 MHz input from the UPduino board
	//output logic clk_12mhz,
    output logic clk_25mhz,   // 25.125 MHz output for the VGA pixel clock
    output logic locked       // high once the PLL is stable
);	
	
	pll_25 pll_ip (
		.ref_clk_i(clk_12mhz),
		.rst_n_i(1'b1),
		.outcore_o(),
		.outglobal_o(clk_25mhz),
		.lock_o(locked)
	);

endmodule