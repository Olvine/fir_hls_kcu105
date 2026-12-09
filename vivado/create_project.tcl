# Recreate the KCU105 block design with the HLS IP and build the bitstream.
# Run scripts/build_hls.sh first (the IP is packaged in hls/fir_hls/hls/impl/ip).
# Usage: vivado -mode batch -source vivado/create_project.tcl
set root [file normalize [file dirname [info script]]/..]
set build $root/vivado/build
create_project fir_hls_kcu105 $build -part xcku040-ffva1156-2-e -force
set_property board_part xilinx.com:kcu105:part0:1.7 [current_project]
set_property ip_repo_paths $root/hls/fir_hls/hls/impl/ip [current_project]
update_ip_catalog
add_files [list $root/vivado/rtl/axis_source.v $root/vivado/rtl/axis_sink.v]
add_files -fileset constrs_1 $root/vivado/constraints/config.xdc
source $root/vivado/fir_bd_hls.tcl
validate_bd_design
save_bd_design
make_wrapper -files [get_files fir_bd.bd] -top
add_files -norecurse $build/fir_hls_kcu105.gen/sources_1/bd/fir_bd/hdl/fir_bd_wrapper.v
set_property top fir_bd_wrapper [current_fileset]
launch_runs impl_1 -to_step write_bitstream -jobs 8
wait_on_run impl_1
puts "Bitstream: $build/fir_hls_kcu105.runs/impl_1/fir_bd_wrapper.bit (probes: fir_bd_wrapper.ltx)"
