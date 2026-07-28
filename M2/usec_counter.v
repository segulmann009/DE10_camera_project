module usec_counter(
input CLOCK50,
output reg [31:0] usec
);
reg [5:0] counterReg;
initial begin
	counterReg = 0;
	usec = 0;
end
always @(posedge CLOCK50) begin
	counterReg <= counterReg + 1;
	if (counterReg ==  50) begin
		counterReg <= 0;
		usec <= usec + 1;
	end
end 
endmodule 