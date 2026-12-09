# On the KCU105, over JTAG only (the configuration flash is never written):
# program the FPGA, write the coefficients through the JTAG to AXI master, arm the ILA on the first input
# sample, start the HLS core with auto-restart, and export the capture for proof/proof.cpp.
# Usage (board connected, hw_server running): vivado -mode batch -source board/board.tcl
set root [file normalize [file dirname [info script]]/..]
set impl $root/vivado/build/fir_hls_kcu105.runs/impl_1
open_hw_manager
connect_hw_server -allow_non_jtag
open_hw_target
set dev [lindex [get_hw_devices xcku040*] 0]
set_property PROGRAM.FILE $impl/fir_bd_wrapper.bit $dev
set_property PROBES.FILE  $impl/fir_bd_wrapper.ltx $dev
program_hw_devices $dev
refresh_hw_device $dev

set axi [get_hw_axis hw_axi_1]
set ila [get_hw_ilas hw_ila_1]
proc axi_write {axi addr data} {
    create_hw_axi_txn -force w $axi -type write -address [format %08X $addr] -data [format %08X $data]
    run_hw_axi [get_hw_axi_txns w]
}
# Registers (xfir_hls_hw.h): CTRL 0x00 (bit0 ap_start, bit7 auto_restart), coef_k at 0x10 + 8*k, saturated 0x50.
set c {-3000 1200 9000 16000 16000 9000 1200 -3000}
for {set k 0} {$k < 8} {incr k} { axi_write $axi [expr {0x10 + 8*$k}] [expr {[lindex $c $k] & 0xFFFF}] }

# Trigger on the first input sample the core accepts (valid and ready), at window position 0.
set_property TRIGGER_COMPARE_VALUE eq1'b1 [get_hw_probes {*slot_0_axis_tvalid *slot_0_axis_tready} -of $ila]
set_property CONTROL.TRIGGER_POSITION 0 $ila
run_hw_ila $ila
axi_write $axi 0x00 0x81
wait_on_hw_ila $ila
display_hw_ila_data [upload_hw_ila_data $ila]
write_hw_ila_data -force -csv_file $root/proof/capture.csv [current_hw_ila_data]

create_hw_axi_txn -force r $axi -type read -address 00000050
run_hw_axi [get_hw_axi_txns r]
puts "saturated = [get_property DATA [get_hw_axi_txns r]]"
puts "Capture: $root/proof/capture.csv  (check it: see README, Proof)"
