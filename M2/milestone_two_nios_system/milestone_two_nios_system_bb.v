
module milestone_two_nios_system (
	accelirq_export,
	camready_export,
	clk_clk,
	hex20_export,
	hex53_export,
	keys_export,
	leds_export,
	reset_reset_n,
	sdramcontroller_addr,
	sdramcontroller_ba,
	sdramcontroller_cas_n,
	sdramcontroller_cke,
	sdramcontroller_cs_n,
	sdramcontroller_dq,
	sdramcontroller_dqm,
	sdramcontroller_ras_n,
	sdramcontroller_we_n,
	spi_MISO,
	spi_MOSI,
	spi_SCLK,
	spi_SS_n,
	sws_export,
	useccounter_export,
	wraddr_export,
	wrdata_export);	

	input		accelirq_export;
	input		camready_export;
	input		clk_clk;
	output	[23:0]	hex20_export;
	output	[23:0]	hex53_export;
	input	[1:0]	keys_export;
	output	[9:0]	leds_export;
	input		reset_reset_n;
	output	[12:0]	sdramcontroller_addr;
	output	[1:0]	sdramcontroller_ba;
	output		sdramcontroller_cas_n;
	output		sdramcontroller_cke;
	output		sdramcontroller_cs_n;
	inout	[15:0]	sdramcontroller_dq;
	output	[1:0]	sdramcontroller_dqm;
	output		sdramcontroller_ras_n;
	output		sdramcontroller_we_n;
	input		spi_MISO;
	output		spi_MOSI;
	output		spi_SCLK;
	output	[1:0]	spi_SS_n;
	input	[9:0]	sws_export;
	input	[31:0]	useccounter_export;
	output	[16:0]	wraddr_export;
	output	[11:0]	wrdata_export;
endmodule
