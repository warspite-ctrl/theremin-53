// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Offline renderer: turns a small score file into a WAV and is used for all measurements.
//   render out.wav <preset index | -1> seconds [score]      score lines: time cmd args
//   note t dur midi vel | set t param value | ramp t0 t1 param v0 v1 | cc t num val | bpm x | bend t semis
#include "ThereminDSP.hpp"
#include "Presets.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
using namespace t53;
struct Ev { double t; int kind; float a, b, c; };
int pidx(const std::string& s) { for (uint32_t i = 0; i < kParamInCount; ++i) if (s == kInfo[i].symbol) return int(i); std::fprintf(stderr, "unknown %s\n", s.c_str()); std::exit(2); }
int main(int argc, char** argv) {
    const double fs = std::getenv("FS") ? atof(std::getenv("FS")) : 48000; const int block = std::getenv("BLOCK") ? atoi(std::getenv("BLOCK")) : 256;
    auto e = std::make_unique<Engine>(); const int pr = atoi(argv[2]);
    if (pr >= 0) for (uint32_t i = 2; i < kParamInCount; ++i) e->set(i, kPresets[pr].v[i - 2]);
    std::vector<Ev> ev; 
    if (argc > 4) { std::ifstream in(argv[4]); std::string line;
        while (std::getline(in, line)) { std::istringstream l(line); std::string c; if (!(l >> c) || c[0] == '#') continue;
            if (c == "note") { double t, d; float n, v; l >> t >> d >> n >> v; ev.push_back({ t, 1, n, v, 0 }); ev.push_back({ t + d, 2, n, 0, 0 }); }
            else if (c == "set") { double t; std::string p; float v; l >> t >> p >> v; if (t <= 0) e->set(pidx(p), v); else ev.push_back({ t, 0, float(pidx(p)), v, 0 }); }
            else if (c == "ramp") { double t0, t1; std::string p; float a, b; l >> t0 >> t1 >> p >> a >> b; const int id = pidx(p); const int n = std::max(1, int((t1 - t0) / 0.005));
                for (int i = 0; i <= n; ++i) ev.push_back({ t0 + (t1 - t0) * i / n, 0, float(id), a + (b - a) * i / n, 0 }); }
            else if (c == "cc") { double t; float n, v; l >> t >> n >> v; ev.push_back({ t, 3, n, v, 0 }); }
            else if (c == "bend") { double t; float v; l >> t >> v; ev.push_back({ t, 4, v, 0, 0 }); }
            else if (c == "bpm") { double b; l >> b; e->tempo(b); } } }
    std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    e->prepare(fs);
    const size_t N = size_t(atof(argv[3]) * fs); std::vector<float> L(N), R(N); size_t k = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (size_t i = 0; i < N;) { size_t n = std::min<size_t>(block, N - i);
        while (k < ev.size() && size_t(ev[k].t * fs) <= i) { const Ev& x = ev[k++]; uint8_t m[3];
            if (x.kind == 0) e->set(uint32_t(x.a), x.b);
            else if (x.kind == 1) { m[0] = 0x90; m[1] = uint8_t(x.a); m[2] = uint8_t(x.b); e->midi(m, 3); }
            else if (x.kind == 2) { m[0] = 0x80; m[1] = uint8_t(x.a); m[2] = 0; e->midi(m, 3); }
            else if (x.kind == 3) { m[0] = 0xB0; m[1] = uint8_t(x.a); m[2] = uint8_t(x.b); e->midi(m, 3); }
            else { const int v = int(8192 + x.a / 2.f * 8191); m[0] = 0xE0; m[1] = v & 127; m[2] = uint8_t(v >> 7); e->midi(m, 3); } }
        if (k < ev.size()) { size_t nx = size_t(ev[k].t * fs); if (nx > i) n = std::min(n, nx - i); }
        e->process(&L[i], &R[i], uint32_t(n)); i += n; }
    const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::fprintf(stderr, "cpu %.2f%%\n", 100 * sec / (N / fs));
    std::ofstream o(argv[1], std::ios::binary); auto w = [&](const void* d, size_t s) { o.write(static_cast<const char*>(d), std::streamsize(s)); };
    const uint32_t bytes = uint32_t(N * 8), riff = bytes + 36, sz = 16, sr = uint32_t(fs), br = sr * 8; const uint16_t f = 3, ch = 2, ba = 8, bits = 32;
    w("RIFF", 4); w(&riff, 4); w("WAVEfmt ", 8); w(&sz, 4); w(&f, 2); w(&ch, 2); w(&sr, 4); w(&br, 4); w(&ba, 2); w(&bits, 2); w("data", 4); w(&bytes, 4);
    for (size_t i = 0; i < N; ++i) { w(&L[i], 4); w(&R[i], 4); }
}
