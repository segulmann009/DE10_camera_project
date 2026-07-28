module M2(
input CLOCK_50,
input [9:0] SW,
input [1:0] KEY,
output [9:0] LEDR,
output [3:0] VGA_R,
output [3:0] VGA_G,
output [3:0] VGA_B,
output VGA_HS,
output VGA_VS,
output	[12:0]		DRAM_ADDR,
output	[1:0]			DRAM_BA,
output				DRAM_CAS_N,
output				DRAM_CKE,
output				DRAM_CLK,
output				DRAM_CS_N,
inout		[15:0]		DRAM_DQ,
output				DRAM_LDQM,
output				DRAM_UDQM,
output				DRAM_RAS_N,
output				DRAM_WE_N,
output [7:0] HEX0, HEX1,HEX2,HEX3,HEX4,HEX5,
output GSENSOR_CS_N,
output GSENSOR_SCLK,
output GSENSOR_SDI,
input  GSENSOR_SDO,
input  [2:1] GSENSOR_INT,
inout [35:0] GPIO
);

assign GPIO[35:12] = 24'bz;
// JP remove: assign MISO = GPIO[7];
assign GPIO[8] = MOSI;
assign GPIO[9] = SCLK;
assign GPIO[5] = CS[0];
assign GPIO[11:10] = 2'bzz;
assign GPIO[4] = 1'bz;
assign GPIO[3] = 1'bz;
assign GPIO[1] = 1'bz;
assign GPIO[0] = 1'bz;
assign GPIO[6] = 1'bz;

//JP
assign GSENSOR_CS_N = CS[1];
assign GSENSOR_SCLK = SCLK;
assign GSENSOR_SDI  = MOSI;
assign MISO         = GSENSOR_CS_N ? GPIO[7] : GSENSOR_SDO;
//

wire vgaCLK;
wire dramCLK;
wire MISO;
wire MOSI;
wire SCLK;
wire [18:0] vgaADDR;
wire [11:0] dataOUT;
wire [16:0] wrADDR;
wire [11:0] wrDATA;
wire [1:0] CS;
VGApll	VGApll_inst (
	.inclk0 (CLOCK_50),
	.c0 (vgaCLK)
	);
pixelBUFFERCOLOUR	pixelBUFFERCOLOUR_inst (
	.clock (vgaCLK),
	.data (wrDATA),
	.rdaddress (vgaADDR),
	.wraddress (wrADDR),
	.wren (1'b1),
	.q (dataOUT)
	);
dramPLL dramPLL_inst(
	.inclk0(CLOCK_50),
	.c0(dramCLK)
);
assign DRAM_CLK = dramCLK;
vga_controller vga_controller_inst(
	.VGA_CLK(vgaCLK),
	.VGA_DATA(dataOUT),
	.VGA_ADDR(vgaADDR),
	.VGA_R(VGA_R),
	.VGA_G(VGA_G),
	.VGA_B(VGA_B),
	.VGA_HS(VGA_HS),
	.VGA_VS(VGA_VS)
	);
wire [31:0] usecs;
usec_counter usec_counter_inst(
	.CLOCK50(CLOCK_50),
	.usec(usecs)
);

milestone_two_nios_system u0 (
	.clk_clk               (CLOCK_50),               //             clk.clk
	.reset_reset_n         (KEY[0]),         //           reset.reset_n
	.accelirq_export       (GSENSOR_INT[1]),       //        accelirq.export
	.useccounter_export    (usecs),    //     useccounter.export
	.camready_export       (GPIO[2]),       //        camready.export
	.wrdata_export         (wrDATA),         //          wrdata.export
	.wraddr_export         (wrADDR),         //          wraddr.export
	.hex53_export          ({HEX5,HEX4,HEX3}),          //           hex53.export
	.hex20_export          ({HEX2,HEX1,HEX0}),          //           hex20.export
	.keys_export           (KEY),           //            keys.export
	.leds_export           (LEDR),           //            leds.export
	.sws_export            (SW),            //             sws.export
	.sdramcontroller_addr  (DRAM_ADDR),  // sdramcontroller.addr
	.sdramcontroller_ba    (DRAM_BA),    //                .ba
	.sdramcontroller_cas_n (DRAM_CAS_N), //                .cas_n
	.sdramcontroller_cke   (DRAM_CKE),   //                .cke
	.sdramcontroller_cs_n  (DRAM_CS_N),  //                .cs_n
	.sdramcontroller_dq    (DRAM_DQ),    //                .dq
	.sdramcontroller_dqm   ({DRAM_UDQM, DRAM_LDQM}),   //                .dqm
	.sdramcontroller_ras_n (DRAM_RAS_N), //                .ras_n
	.sdramcontroller_we_n  (DRAM_WE_N),  //                .we_n
	.spi_MISO              (MISO),              //             spi.MISO
	.spi_MOSI              (MOSI),              //                .MOSI
	.spi_SCLK              (SCLK),              //                .SCLK
	.spi_SS_n              (CS)               //                .SS_n
);




endmodule 