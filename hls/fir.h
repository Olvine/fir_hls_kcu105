// fir.h - 8-tap FIR filter, the same filter as the Vivado tutorial's RTL version.
#pragma once
#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

constexpr int TAPS = 8;
typedef ap_axis<16, 0, 0, 0> sample_t;   // AXI4-Stream beat: 16-bit TDATA and TLAST

void fir_hls(hls::stream<sample_t>& in, hls::stream<sample_t>& out,
             const ap_int<16> coef[TAPS], ap_uint<1>& saturated);
