// DEP: block-design test sink for the Vivado tutorial (module reference in IP Integrator).
// Accepts samples on three cycles out of four (free-running pattern, so it never waits for the
// source) and exposes the last sample and a sample count for a VIO.
`default_nettype none
module axis_sink (
    input  wire        aclk,
    input  wire        aresetn,
    input  wire [15:0] s_axis_tdata,
    input  wire        s_axis_tvalid,
    output wire        s_axis_tready,
    input  wire        s_axis_tlast,
    output reg  [15:0] last_sample,
    output reg  [31:0] sample_count
);
    reg [1:0] beat;
    always @(posedge aclk) begin
        if (!aresetn) begin
            beat <= 2'd0;
            last_sample <= 16'd0;
            sample_count <= 32'd0;
        end else begin
            beat <= beat + 2'd1;
            if (s_axis_tvalid && s_axis_tready) begin
                last_sample <= s_axis_tdata;
                sample_count <= sample_count + 32'd1;
            end
        end
    end
    assign s_axis_tready = beat != 2'd0;
    wire unused_last = s_axis_tlast;
endmodule
`default_nettype wire
