# FIR Filter in C++ with Vitis HLS on the KCU105

The project of the Vitis HLS tutorial: the Vivado tutorial's 8-tap FIR filter, written again in C++ with
Vitis HLS 2025.2. It runs on the AMD KCU105 board and is checked sample by sample against the C++ model. It is
then compared with the hand-written RTL.

**Tools:** Vitis 2025.2 and Vivado 2025.2  ·  **Board:** AMD KCU105 (xcku040-ffva1156-2-e)

| Path | Contents |
|---|---|
| `hls/fir.h`, `hls/fir.cpp` | The kernel: AXI4-Stream in and out, coefficients and a sticky `saturated` flag over AXI4-Lite |
| `hls/fir_tb.cpp` | Self-checking C testbench with an independent reference model (243 checks) |
| `hls/hls_config.cfg` | Component configuration: part, 8 ns clock, sources, top function, testbench |
| `hls/variants/` | `fir_v1_ii8.cpp`: the first version, without `ARRAY_PARTITION` (II = 8). `fir_agent_dsp_chain.cpp`: the AI agent's variant from the video's bonus chapter |
| `scripts/build_hls.sh` | C simulation, C synthesis, co-simulation, IP packaging, out-of-context implementation |
| `vivado/` | Block design (`fir_bd_hls.tcl`), test source and sink, constraints, `create_project.tcl` (bitstream) |
| `board/board.tcl` | Programs the FPGA over JTAG, writes the coefficients, captures both streams with the ILA |
| `proof/` | `proof.cpp` runs a capture through the same `fir.cpp` and compares; `capture_kcu105.csv` is a real capture |
| `compare/` | The hand-written RTL filter (`fir_axis.sv`), its out-of-context build script, `compare.py` |

> Vitis HLS rejects paths that contain spaces. Clone the repository into a path without spaces.

## Build

```bash
source <install>/2025.2/Vitis/settings64.sh
scripts/build_hls.sh                                  # csim, csynth, cosim, package, impl (or one step by name)
vivado -mode batch -source vivado/create_project.tcl  # block design with the HLS IP, bitstream
vivado -mode batch -source board/board.tcl            # board connected: program over JTAG, capture
```

`board.tcl` programs the FPGA over JTAG only. It never writes the configuration flash, so the design is gone at
power-off.

## Register map (AXI4-Lite `s_axi_control`, at address 0x0 behind the JTAG to AXI master)

| Offset | Register |
|---|---|
| 0x00 | Control: bit 0 `ap_start`, 1 `ap_done`, 2 `ap_idle`, 3 `ap_ready`, 7 `auto_restart` |
| 0x10 + 8·k | `coef_k`, signed Q1.15 (k = 0 … 7) |
| 0x50 | `saturated` (sticky), 0x54 its valid bit |

One call filters one frame, up to TLAST. The board's test source never sends TLAST, so writing 0x81 (start plus
auto-restart) keeps the filter running.

## Proof against the C++ model

```bash
cd proof
g++ -std=c++17 -I"$XILINX_HLS/include" -I../hls proof.cpp ../hls/fir.cpp -o proof
./proof capture_kcu105.csv      # or capture.csv from board/board.tcl
```

On the stored capture, 756 of 756 compared outputs match the C++ model exactly. The first 9 outputs are skipped,
for two reasons:

- the IP's AXI4-Stream input has a 2-deep register slice, which accepts 2 samples right after reset, before the
  ILA is armed;
- the delay line needs 7 more samples to fill.

## Measured results (from this project's reports)

| | Result |
|---|---|
| First synthesis (`variants/fir_v1_ii8.cpp`) | II = 8: the coefficient array is a memory with limited ports |
| With `ARRAY_PARTITION` (`fir.cpp`) | II = 1, iteration latency 6; estimate: 780 FF, 573 LUT, 8 DSP |
| C/RTL co-simulation | Pass, the same 243 checks |
| Out-of-context implementation (8 ns) | 334 LUT, 462 FF, 8 DSP; clock period 4.402 ns |
| In the block design (100 MHz) | WNS +5.88 ns, 8 DSPs in the whole design |
| Hand-written RTL, same flow (8 ns) | 152 LUT, 247 FF, 10 DSP; clock period 3.686 ns |
| Source lines | 55 (C++) against 191 (SystemVerilog) |

The agent's variant replaces the balanced adder tree with one chain of multiply-adds through the DSPs. In C
synthesis it estimates 411 LUT and 742 FF at II = 1, with an iteration latency of 12 instead of 6. These are
estimates only: no co-simulation or implementation was run.
