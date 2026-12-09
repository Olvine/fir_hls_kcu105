#!/usr/bin/env bash
# Run the HLS flow on hls/ from the command line (the same steps as the Vitis IDE's Flow panel).
# Usage: scripts/build_hls.sh [csim|csynth|cosim|package|impl|all]   (default: all)
# Needs Vitis 2025.2: source <install>/2025.2/Vitis/settings64.sh first.
set -euo pipefail
cd "$(dirname "$0")/../hls"
step="${1:-all}"
run() { echo "== $1"; shift; "$@"; }
[[ $step == csim    || $step == all ]] && run "C simulation"      vitis-run --mode hls --csim    --config hls_config.cfg --work_dir fir_hls
[[ $step == csynth  || $step == all ]] && run "C synthesis"       v++ -c --mode hls             --config hls_config.cfg --work_dir fir_hls
[[ $step == cosim   || $step == all ]] && run "C/RTL co-sim"      vitis-run --mode hls --cosim   --config hls_config.cfg --work_dir fir_hls
[[ $step == package || $step == all ]] && run "Package IP"        vitis-run --mode hls --package --config hls_config.cfg --work_dir fir_hls
[[ $step == impl    || $step == all ]] && run "Implementation"    vitis-run --mode hls --impl    --config hls_config.cfg --work_dir fir_hls
echo "Reports: hls/fir_hls/hls/syn/report, hls/fir_hls/hls/sim/report, hls/fir_hls/hls/impl/report"
