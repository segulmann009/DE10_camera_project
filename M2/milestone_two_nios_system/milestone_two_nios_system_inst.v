	milestone_two_nios_system u0 (
		.accelirq_export       (<connected-to-accelirq_export>),       //        accelirq.export
		.camready_export       (<connected-to-camready_export>),       //        camready.export
		.clk_clk               (<connected-to-clk_clk>),               //             clk.clk
		.hex20_export          (<connected-to-hex20_export>),          //           hex20.export
		.hex53_export          (<connected-to-hex53_export>),          //           hex53.export
		.keys_export           (<connected-to-keys_export>),           //            keys.export
		.leds_export           (<connected-to-leds_export>),           //            leds.export
		.reset_reset_n         (<connected-to-reset_reset_n>),         //           reset.reset_n
		.sdramcontroller_addr  (<connected-to-sdramcontroller_addr>),  // sdramcontroller.addr
		.sdramcontroller_ba    (<connected-to-sdramcontroller_ba>),    //                .ba
		.sdramcontroller_cas_n (<connected-to-sdramcontroller_cas_n>), //                .cas_n
		.sdramcontroller_cke   (<connected-to-sdramcontroller_cke>),   //                .cke
		.sdramcontroller_cs_n  (<connected-to-sdramcontroller_cs_n>),  //                .cs_n
		.sdramcontroller_dq    (<connected-to-sdramcontroller_dq>),    //                .dq
		.sdramcontroller_dqm   (<connected-to-sdramcontroller_dqm>),   //                .dqm
		.sdramcontroller_ras_n (<connected-to-sdramcontroller_ras_n>), //                .ras_n
		.sdramcontroller_we_n  (<connected-to-sdramcontroller_we_n>),  //                .we_n
		.spi_MISO              (<connected-to-spi_MISO>),              //             spi.MISO
		.spi_MOSI              (<connected-to-spi_MOSI>),              //                .MOSI
		.spi_SCLK              (<connected-to-spi_SCLK>),              //                .SCLK
		.spi_SS_n              (<connected-to-spi_SS_n>),              //                .SS_n
		.sws_export            (<connected-to-sws_export>),            //             sws.export
		.useccounter_export    (<connected-to-useccounter_export>),    //     useccounter.export
		.wraddr_export         (<connected-to-wraddr_export>),         //          wraddr.export
		.wrdata_export         (<connected-to-wrdata_export>)          //          wrdata.export
	);

