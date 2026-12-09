// fir_tb.cpp - VER: self-checking testbench. The reference model is written independently of the kernel:
// 64-bit integers, floor division, and its own delay line.
#include <cstdio>
#include <cstdint>
#include <vector>
#include "fir.h"

static int16_t reference(std::vector<int64_t>& history, int64_t x, const int64_t* c, bool& sat) {
    history.insert(history.begin(), x);
    history.pop_back();
    int64_t sum = 0;
    for (int k = 0; k < TAPS; k++) sum += history[k] * c[k];
    int64_t q = sum + 16384;                                   // round half up
    q = (q >= 0) ? q / 32768 : -((-q + 32767) / 32768);        // floor division by 2^15
    if (q > 32767)  { sat = true; return 32767; }
    if (q < -32768) { sat = true; return -32768; }
    return (int16_t)q;
}

int main() {
    const int64_t coef_sets[3][TAPS] = {
        {4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096},       // moving average (1/8 each, the default)
        {32767, 0, 0, 0, 0, 0, 0, 0},                           // almost a straight wire
        {-3000, 1200, 9000, 16000, 16000, 9000, 1200, -3000}};  // low-pass with a gain above 1

    std::vector<int64_t> x;                                     // 80 test samples
    for (int i = 0; i < 16; i++) x.push_back(i == 0 ? 32767 : 0);            // impulse
    for (int i = 0; i < 16; i++) x.push_back(10000);                          // step
    for (int i = 0; i < 32; i++) x.push_back((i / 4) % 2 ? -20000 : 20000);  // square wave
    for (int i = 0; i < 16; i++) x.push_back(i % 2 ? -32768 : 32767);        // full-scale corners

    int errors = 0, checks = 0;
    bool sticky = false;                                        // the kernel's flag stays set
    for (int set = 0; set < 3; set++) {
        ap_int<16> coef[TAPS];
        for (int k = 0; k < TAPS; k++) coef[k] = coef_sets[set][k];
        hls::stream<sample_t> in, out;
        ap_uint<1> saturated;

        // flush the kernel's delay line with one frame of 8 zeros
        for (int i = 0; i < TAPS; i++) { sample_t z; z.data = 0; z.last = (i == TAPS - 1); in.write(z); }
        fir_hls(in, out, coef, saturated);
        for (int i = 0; i < TAPS; i++) out.read();

        // one frame of test samples
        for (size_t i = 0; i < x.size(); i++) { sample_t v; v.data = x[i]; v.last = (i + 1 == x.size()); in.write(v); }
        fir_hls(in, out, coef, saturated);

        std::vector<int64_t> history(TAPS, 0);
        bool sat = false;
        for (size_t i = 0; i < x.size(); i++) {
            sample_t o = out.read();
            int16_t want = reference(history, x[i], coef_sets[set], sat);
            checks++;
            if ((int16_t)o.data != want || (bool)o.last != (i + 1 == x.size())) {
                if (errors < 10) printf("MISMATCH set %d sample %zu: got %d, want %d\n", set, i, (int)(int16_t)o.data, want);
                errors++;
            }
        }
        sticky = sticky || sat;
        checks++;
        if ((bool)saturated != sticky) { printf("SATURATED flag: got %d, want %d\n", (int)saturated, (int)sticky); errors++; }
    }
    if (errors == 0) printf("TEST PASSED (%d checks)\n", checks);
    else             printf("TEST FAILED (%d errors)\n", errors);
    return errors ? 1 : 0;
}
