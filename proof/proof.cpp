// proof.cpp - runs the captured board input through the same C++ kernel (fir.cpp) and compares the result,
// sample by sample, with the output captured on the board.
// Build: g++ -std=c++17 -I/opt/Xilinx/2025.2/Vitis/include proof.cpp fir.cpp -o proof && ./proof capture.csv
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "fir.h"

// The board's coefficients, as written over JTAG to AXI.
static const int COEF[TAPS] = {-3000, 1200, 9000, 16000, 16000, 9000, 1200, -3000};
// The IP's AXI4-Stream input has a 2-deep register slice. It accepted 2 samples right after reset, before the
// ILA was armed, so the capture starts at the kernel's third input. The first outputs depend on those 2 samples
// and on the delay line filling up, so they are not compared.
static const int BUFFERED = 2;
static const int SKIP = BUFFERED + TAPS - 1;

int main(int argc, char** argv) {
    std::ifstream csv(argc > 1 ? argv[1] : "capture.csv");
    std::string line, header;
    std::getline(csv, header);
    std::vector<std::string> names;
    std::stringstream hs(header);
    for (std::string f; std::getline(hs, f, ',');) names.push_back(f);
    auto column = [&](const std::string& end) {          // e.g. "slot_0_axis_tdata[15:0]"
        for (size_t i = 0; i < names.size(); i++)
            if (names[i].size() >= end.size() && names[i].compare(names[i].size() - end.size(), end.size(), end) == 0)
                return (int)i;
        std::fprintf(stderr, "no column %s\n", end.c_str());
        std::exit(2);
    };
    int in_d = column("slot_0_axis_tdata[15:0]"), in_v = column("slot_0_axis_tvalid"), in_r = column("slot_0_axis_tready");
    int out_d = column("slot_1_axis_tdata[15:0]"), out_v = column("slot_1_axis_tvalid"), out_r = column("slot_1_axis_tready");
    std::getline(csv, line);                             // radix row: HEX, or SIGNED if the waveform showed signed
    std::vector<std::string> radix;
    std::stringstream rs(line);
    for (std::string f; std::getline(rs, f, ',');) radix.push_back(f);
    auto value = [&](const std::string& text, int col) {
        return (int16_t)std::strtol(text.c_str(), nullptr, radix[col].find("HEX") != std::string::npos ? 16 : 10);
    };

    std::vector<int16_t> x, board;                       // samples where valid and ready were both 1
    while (std::getline(csv, line)) {
        std::vector<std::string> f;
        std::stringstream ls(line);
        for (std::string v; std::getline(ls, v, ',');) f.push_back(v);
        if (f[in_v] == "1" && f[in_r] == "1") x.push_back(value(f[in_d], in_d));
        if (f[out_v] == "1" && f[out_r] == "1") board.push_back(value(f[out_d], out_d));
    }

    // One frame through the C++ kernel: 2 placeholders for the uncaptured samples, then the captured input,
    // with TLAST on the final sample.
    hls::stream<sample_t> in, out;
    x.insert(x.begin(), BUFFERED, 0);
    for (size_t i = 0; i < x.size(); i++) {
        sample_t s;
        s.data = x[i]; s.keep = -1; s.strb = -1; s.last = (i + 1 == x.size());
        in.write(s);
    }
    ap_int<16> coef[TAPS];
    for (int k = 0; k < TAPS; k++) coef[k] = COEF[k];
    ap_uint<1> saturated;
    fir_hls(in, out, coef, saturated);

    size_t matches = 0, compared = 0;
    for (size_t i = 0; i < board.size(); i++) {
        int16_t model = (int16_t)out.read().data;
        if (i < SKIP) continue;
        compared++;
        if (model == board[i]) matches++;
        else if (compared - matches <= 5) std::printf("output %zu: board %d, C++ model %d\n", i, board[i], model);
    }
    while (!out.empty()) out.read();                     // outputs the board produced after the capture ended
    std::printf("captured: %zu input samples, %zu output samples\n", x.size() - BUFFERED, board.size());
    std::printf("compared: %zu outputs (the first %d are skipped)\n", compared, SKIP);
    std::printf("%zu of %zu match the C++ model exactly\n", matches, compared);
    return matches == compared && compared > 0 ? 0 : 1;
}
