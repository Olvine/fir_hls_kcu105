// DEP: block-design test source for the Vivado tutorial (module reference in IP Integrator).
// A square wave of selectable amplitude plus small LFSR noise, sent as AXI4-Stream samples.
// amplitude_sel (from a VIO): 0 = off, 1 = +/-4000, 2 = +/-12000, 3 = +/-30000 (drives saturation).
`default_nettype none
module axis_source (
    input  wire        aclk,
    input  wire        aresetn,
    input  wire [1:0]  amplitude_sel,
    output reg  [15:0] m_axis_tdata,
    output reg         m_axis_tvalid,
    input  wire        m_axis_tready,
    output wire        m_axis_tlast
);
    reg [15:0] lfsr;
    reg [5:0]  phase;
    reg [15:0] level;
    always @(*) begin
        case (amplitude_sel)
            2'd0: level = 16'd0;
            2'd1: level = 16'd4000;
            2'd2: level = 16'd12000;
            default: level = 16'd30000;
        endcase
    end
    always @(posedge aclk) begin
        if (!aresetn) begin
            lfsr <= 16'hACE1;
            phase <= 6'd0;
            m_axis_tdata <= 16'd0;
            m_axis_tvalid <= 1'b0;
        end else if (!m_axis_tvalid || m_axis_tready) begin
            lfsr <= {lfsr[14:0], lfsr[15] ^ lfsr[13] ^ lfsr[12] ^ lfsr[10]};
            phase <= phase + 6'd1;
            m_axis_tdata <= (phase[5] ? level : (16'd0 - level)) + {{8{lfsr[7]}}, lfsr[7:0]};
            m_axis_tvalid <= 1'b1;
        end
    end
    assign m_axis_tlast = 1'b0;
endmodule
`default_nettype wire
