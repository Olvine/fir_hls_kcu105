// fir.cpp - SYN: 8-tap FIR. Q1.15 coefficients, round half up, saturate to 16 bits.
// One call filters one frame: samples until TLAST.
#include "fir.h"

void fir_hls(hls::stream<sample_t>& in, hls::stream<sample_t>& out,
             const ap_int<16> coef[TAPS], ap_uint<1>& saturated) {
#pragma HLS INTERFACE axis port=in
#pragma HLS INTERFACE axis port=out
#pragma HLS INTERFACE s_axilite port=coef
#pragma HLS INTERFACE s_axilite port=saturated
#pragma HLS INTERFACE s_axilite port=return
#pragma HLS ARRAY_PARTITION variable=coef complete

    static ap_int<16> taps[TAPS];      // the delay line keeps its samples between calls
    static ap_uint<1> sat = 0;         // sticky saturation flag
    bool last = false;

samples:
    while (!last) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=1024 avg=64
        sample_t s = in.read();

        // shift the new sample into the delay line
        for (int k = TAPS - 1; k > 0; k--) taps[k] = taps[k - 1];
        taps[0] = s.data;

        // multiply and accumulate: 8 products of 16 x 16 bits. The accumulator starts at the
        // rounding constant 2^14, so the round-half-up add runs inside the DSP chain.
        ap_int<35> acc = 16384;
#pragma HLS EXPRESSION_BALANCE off
        for (int k = 0; k < TAPS; k++) acc += taps[k] * coef[k];

        // Q1.15 back to 16 bits: round half up, then saturate
        ap_int<35> scaled = acc >> 15;        // acc already holds + 16384
        ap_int<16> y;
        if (scaled > 32767)       { y = 32767;  sat = 1; }
        else if (scaled < -32768) { y = -32768; sat = 1; }
        else                      { y = scaled; }

        sample_t o;
        o.data = y; o.last = s.last; o.keep = -1; o.strb = -1;
        out.write(o);
        saturated = sat;
        last = s.last;
    }
}
