# Out-of-context synthesis, place and route of the hand-written RTL filter, with the same 8 ns clock as the HLS run.
read_verilog -sv fir_axis.sv
synth_design -top fir_axis -part xcku040-ffva1156-2-e -mode out_of_context
create_clock -name aclk -period 8.0 [get_ports aclk]
report_utilization -file post_synth_util.rpt
report_timing_summary -file post_synth_timing.rpt
opt_design; place_design; route_design
report_utilization -file post_route_util.rpt
report_timing_summary -file post_route_timing.rpt
