// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Automatic checks of the sound engine, run by every build on GitHub. Ends with an error code if anything is wrong.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <random>
#include <vector>
#define private public // the checks damage the inside of the engine on purpose
#include "ThereminDSP.hpp"
#undef private
#include "Presets.hpp"
using namespace t53;
static int failed = 0;
static void expect(bool ok, const char* what, double value) { std::printf("%s  %s (%.4f)\n", ok ? "ok  " : "FAIL", what, value); if (!ok) ++failed; }
struct Rig {
    std::unique_ptr<Engine> e = std::make_unique<Engine>(); double fs; uint32_t block; std::vector<float> l, r; float peak = 0; bool finite = true;
    Rig(double f = 48000, uint32_t b = 256) : fs(f), block(b), l(b), r(b) {}
    void preset(uint32_t i) { for (uint32_t k = 2; k < kParamInCount; ++k) e->set(k, kPresets[i].v[k - 2]); }
    void note(int n, int v) { const uint8_t m[3] = { uint8_t(v ? 0x90 : 0x80), uint8_t(n), uint8_t(v) }; e->midi(m, 3); }
    // plays on and returns the left channel
    std::vector<float> run(double sec) {
        std::vector<float> out; peak = 0; const size_t n = size_t(sec * fs);
        while (out.size() < n) { const uint32_t c = uint32_t(std::min<size_t>(block, n - out.size())); e->process(l.data(), r.data(), c);
            for (uint32_t i = 0; i < c; ++i) { if (!std::isfinite(l[i]) || !std::isfinite(r[i])) finite = false; peak = std::max(peak, std::max(std::fabs(l[i]), std::fabs(r[i]))); out.push_back(l[i]); } }
        return out;
    }
};
// loudest frequency near f, as a deviation in cents
static double cents(const std::vector<float>& x, double fs, double f) {
    double best = 0, at = 0;
    for (double c = -60; c <= 60; c += 0.5) { const double w = 2 * M_PI * f * std::pow(2, c / 1200) / fs; double a = 0, b = 0;
        for (size_t i = 0; i < x.size(); ++i) { const double h = 0.5 - 0.5 * std::cos(2 * M_PI * double(i) / double(x.size())); a += h * x[i] * std::cos(w * double(i)); b += h * x[i] * std::sin(w * double(i)); }
        if (a * a + b * b > best) { best = a * a + b * b; at = c; } }
    return at;
}
int main() {
    { Rig g; g.preset(0); g.e->prepare(g.fs); g.run(2); expect(g.peak == 0, "silent while nobody plays", g.peak); }
    for (const int n : { 45, 69, 81 }) { Rig g; g.preset(0); g.e->set(kVibDepth, 0); g.e->set(kDrift, 0); g.e->set(kNoise, 0); g.e->set(kDelayOn, 0); g.e->set(kReverbOn, 0); g.e->prepare(g.fs);
        g.note(n, 100); g.run(1); const double c = cents(g.run(1), g.fs, 440 * std::pow(2, (n - 69) / 12.0)); expect(std::fabs(c) <= 1.5, "MIDI notes are in tune, deviation in cents", c); }
    { Rig g; g.preset(0); g.e->prepare(g.fs); g.e->set(kPitch, .5f); g.e->set(kVolume, .8f); g.run(1); const float on = g.peak; g.e->set(kVolume, 0); g.run(12); g.run(1);
        expect(on > .05f, "Volume hand makes a sound", on); expect(g.peak < 1e-3f, "and fades out again", g.peak); }
    float low = 9, high = 0; bool fine = true;
    for (uint32_t i = 0; i < kNumPresets; ++i) { Rig g; g.preset(i); g.e->prepare(g.fs); g.note(57, 100); g.run(3); low = std::min(low, g.peak); high = std::max(high, g.peak); fine &= g.finite; }
    expect(fine && low > .03f, "every preset sounds, quietest peak", low); expect(high <= 1.0f, "no preset overloads, loudest peak", high);
    std::mt19937 rnd(53); std::uniform_real_distribution<float> u(0, 1); fine = true; high = 0;
    const double rates[] = { 44100, 48000, 96000 }; const uint32_t blocks[] = { 1, 37, 512 };
    for (int t = 0; t < 40; ++t) { Rig g(rates[rnd() % 3], blocks[rnd() % 3]);
        for (uint32_t k = 2; k < kParamInCount; ++k) { if (k == kOutput) continue; const float c = u(rnd), x = c < .3f ? 0 : c > .7f ? 1 : u(rnd); g.e->set(k, kInfo[k].min + x * (kInfo[k].max - kInfo[k].min)); }
        g.e->prepare(g.fs); g.note(40, 127); g.run(.5); high = std::max(high, g.peak); g.note(40, 0); g.note(95, 20); g.run(.5); high = std::max(high, g.peak); g.note(95, 0); g.e->set(kVolume, 1); g.run(.5); high = std::max(high, g.peak); fine &= g.finite; }
    expect(fine, "extreme settings stay stable", 40); expect(high <= 1.5f, "and within limits, highest peak", high);
    int lost = 0; // a broken value inside the engine must neither come out nor stay
    for (int c = 0; c < 14; ++c) { Rig g; g.preset(0); g.e->prepare(g.fs); g.e->set(kVolume, .8f); g.run(1); Engine& e = *g.e;
        float* const at[] = { &e.s[kCutoff], &e.s[kRevSize], &e.echo.ph, &e.echo.cur, &e.hall.ph[3], &e.note, &e.vN, &e.env, &e.trem, &e.wanS, &e.jitS, &e.drv.y1, &e.nz.ic1, &e.droneLfo };
        *at[c] = std::numeric_limits<float>::quiet_NaN(); g.run(1.5); g.run(.5); if (!g.finite || g.peak < .05f) ++lost; }
    { Rig g; g.preset(0); g.e->prepare(g.fs); g.e->set(kCutoff, std::numeric_limits<float>::quiet_NaN()); g.e->set(kVolume, .8f); g.run(1); if (!g.finite || g.peak < .05f) ++lost; }
    expect(lost == 0, "recovers from broken values, cases lost", lost);
    std::printf(failed ? "%d checks failed\n" : "all checks passed\n", failed); return failed ? 1 : 0;
}
