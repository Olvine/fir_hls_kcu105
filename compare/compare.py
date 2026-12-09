"""HLS vs hand-written RTL, from the two out-of-context implementation reports (8 ns clock each).
Run scripts/build_hls.sh (impl) and compare/ooc_rtl.tcl (in compare/) first."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HLS = ROOT / "hls/fir_hls/hls/impl/report/verilog/fir_hls_export.rpt"
RTL = ROOT / "compare"


def hls() -> dict:
    t = HLS.read_text()
    get = lambda key: re.search(rf"^{key}:\s+([\d.]+)", t, re.M).group(1)
    return {"LUT": get("LUT"), "FF": get("FF"), "DSP": get("DSP"), "period": float(get("CP achieved post-implementation"))}


def rtl() -> dict:
    u = (RTL / "post_route_util.rpt").read_text()
    get = lambda name: re.search(rf"^\| {name}\s+\|\s+(\d+)", u, re.M).group(1)
    wns = float(re.search(r"WNS\(ns\).*?\n\s*-+.*?\n\s*(-?\d+\.\d+)", (RTL / "post_route_timing.rpt").read_text(), re.S).group(1))
    return {"LUT": get("CLB LUTs"), "FF": get("CLB Registers"), "DSP": get("DSPs"), "period": 8.0 - wns}


def lines(*paths) -> int:
    return sum(len(Path(p).read_text().splitlines()) for p in paths)


h, r = hls(), rtl()
rows = [
    ("Source lines", lines(ROOT / "hls/fir.cpp", ROOT / "hls/fir.h"), lines(RTL / "fir_axis.sv")),
    ("LUTs", h["LUT"], r["LUT"]),
    ("Flip-flops", h["FF"], r["FF"]),
    ("DSPs", h["DSP"], r["DSP"]),
    ("Clock period achieved (ns)", f"{h['period']:.3f}", f"{r['period']:.3f}"),
    ("Max clock (MHz)", f"{1000 / h['period']:.0f}", f"{1000 / r['period']:.0f}"),
]
print(f"{'':28s}{'HLS (C++)':>12s}{'RTL (SV)':>12s}")
for name, a, b in rows:
    print(f"{name:28s}{str(a):>12s}{str(b):>12s}")
