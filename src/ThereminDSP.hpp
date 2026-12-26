// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - sound engine. Header only, no allocation while playing.
#pragma once
#include "Params.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

namespace t53 {

constexpr float kPi = 3.14159265358979f, kTau = 6.28318530717959f;
inline float clampf(float x, float a, float b) { return x > a ? (x < b ? x : b) : a; } // a broken value (NaN) becomes a
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float noteHz(float n) { return 440.f * std::exp2((n - 69.f) / 12.f); }

struct Rng { // xorshift, one per use so that renders are repeatable
    uint32_t s = 0x53u;
    float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return static_cast<float>(static_cast<int32_t>(s)) * 4.6566129e-10f; }
    float uni() { return bi() * 0.5f + 0.5f; }
};

// trapezoidal state-variable filter (stays stable while the cutoff is swept)
struct Svf {
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set(float hz, float q, float fs) {
        const float g = std::tan(kPi * clampf(hz, 10.f, fs * 0.46f) / fs);
        k = 1.f / q; a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float lp(float x) { float bp; return run(x, bp); }
    float bp(float x) { float b; run(x, b); return b * k; } // unity gain at the centre
    float run(float x, float& b) {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2; b = v1; return v2;
    }
    void clear() { ic1 = ic2 = 0; }
};

struct OnePole { float z = 0; float lp(float x, float c) { z += c * (x - z); return z; } };
inline float poleCoef(float hz, float fs) { return 1.f - std::exp(-kTau * clampf(hz, 0.01f, fs * 0.49f) / fs); }

// ---- oscillator: four band-limited single-cycle waves, one table per octave ---------------------
class WaveBank {
public:
    static constexpr int N = 2048, Waves = 4, Mips = 11;
    void build(float fs) {
        if (fs == fFs) return;
        fFs = fs;
        for (int w = 0; w < Waves; ++w) {
            float norm = 1.f;
            for (int m = 0; m < Mips; ++m) {
                auto& t = tab[w][m];
                std::array<double, N> acc {};
                const int H = std::max(1, std::min(N / 4, static_cast<int>(0.46f * fs / (20.f * std::exp2(float(m + 1))))));
                for (int h = 1; h <= H; ++h) {
                    double a, p; partial(w, h, a, p);
                    if (std::fabs(a) < 1e-5) continue;
                    // rotate a phasor instead of calling sin() per point
                    const double d = 2.0 * M_PI * h / N, cd = std::cos(d), sd = std::sin(d);
                    double c = std::cos(p), s = std::sin(p);
                    for (int i = 0; i < N; ++i) { acc[i] += a * s; const double nc = c * cd - s * sd; s = s * cd + c * sd; c = nc; }
                }
                if (m == 0) { double e = 0; for (double v : acc) e += v * v; norm = static_cast<float>(0.5 / std::sqrt(e / N)); }
                for (int i = 0; i < N; ++i) t[i] = static_cast<float>(acc[i]) * norm;
                t[N] = t[0];
            }
        }
    }
    struct Pick { int w0, m0; float wf, mf; };
    static Pick pick(float hz, float wave) {
        Pick p;
        const float x = clampf(std::log2(std::max(hz, 20.f) / 20.f), 0.f, Mips - 1.001f);
        p.m0 = static_cast<int>(x); p.mf = x - p.m0;
        const float w = clampf(wave, 0.f, 1.f) * (Waves - 1.001f);
        p.w0 = static_cast<int>(w); p.wf = w - p.w0;
        return p;
    }
    float read(const Pick& p, float ph) const {
        const float x = ph * N; const int i = static_cast<int>(x) & (N - 1); const float f = x - std::floor(x);
        auto at = [&](int w, int m) { const auto& t = tab[w][m]; return t[i] + f * (t[i + 1] - t[i]); };
        const float a = lerp(at(p.w0, p.m0), at(p.w0, p.m0 + 1), p.mf);
        const float b = lerp(at(p.w0 + 1, p.m0), at(p.w0 + 1, p.m0 + 1), p.mf);
        return lerp(a, b, p.wf);
    }
private:
    static void partial(int w, int h, double& a, double& p) {
        switch (w) {
        case 0: a = h == 1 ? 1.0 : h == 2 ? 0.035 : h == 3 ? 0.012 : 0.0; p = 0; break;           // pure
        case 1: a = std::pow(0.60, h - 1) * (h == 2 ? 1.15 : 1.0); p = 0.35 * (h - 1); break;       // detector tube
        case 2: a = 1.0 / h * std::exp(-h / 90.0); p = 0; break;                                    // saw
        default: { const double d = 0.17; a = std::sin(M_PI * h * d) / h * std::exp(-h / 140.0) * 1.6; p = M_PI / 2; } // narrow pulse
        }
    }
    float fFs = 0;
    std::array<std::array<std::array<float, N + 1>, Mips>, Waves> tab;
};

// ---- triode-like overdrive, four times oversampled ------------------------------------------------
class Drive {
public:
    Drive() {
        double sum = 0;
        for (int i = 0; i < T; ++i) { // Kaiser windowed sinc
            const double x = i - (T - 1) / 2.0, fc = 0.105;
            const double s = x == 0 ? 2 * fc : std::sin(2 * M_PI * fc * x) / (M_PI * x);
            const double r = 2.0 * i / (T - 1) - 1.0;
            h[i] = static_cast<float>(s * bessel(8.0 * std::sqrt(std::max(0.0, 1 - r * r))) / bessel(8.0)); sum += h[i];
        }
        for (auto& v : h) v = static_cast<float>(v / sum);
        clear();
    }
    void clear() { std::memset(up, 0, sizeof up); std::memset(dn, 0, sizeof dn); pu = pd = 0; x1 = y1 = 0; }
    float run(float x, float gain, float bias) {
        pu = (pu - 1) & 15; up[pu] = up[pu + 16] = x;
        const float off = std::tanh(bias);
        for (int p = 0; p < 4; ++p) {
            float s = 0;
            for (int j = 0; j < 16; ++j) s += h[j * 4 + p] * up[pu + j];
            s = std::tanh(s * 4.f * gain + bias) - off;
            pd = (pd - 1) & 63; dn[pd] = dn[pd + 64] = s;
        }
        float o = 0;
        for (int j = 0; j < T; ++j) o += h[j] * dn[pd + j];
        y1 = o - x1 + 0.9985f * y1; x1 = o; // remove the offset the bias leaves
        return y1;
    }
private:
    static constexpr int T = 64;
    static double bessel(double x) { double s = 1, t = 1; for (int k = 1; k < 25; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
    float h[T], up[32], dn[128], x1, y1; int pu, pd;
};

// ---- tape-like stereo echo -----------------------------------------------------------------------
class Echo {
public:
    void prepare(float sr) { fs = sr; n = static_cast<int>(sr * 4.2f) + 8; for (auto& b : buf) b.assign(n, 0.f); w = 0; }
    void clear() { for (auto& b : buf) std::fill(b.begin(), b.end(), 0.f); for (auto& f : lo) f.z = 0; for (auto& f : hi) f.z = 0; }
    void run(float in, float time, float fb, float& l, float& r) {
        cur += (time - cur) * slew; // time changes bend the pitch like a tape motor
        ph += 0.7f / fs; if (ph >= 1) ph -= 1;
        const float wow = std::sin(kTau * ph) * 0.00025f * fs;
        const float a = get(0, cur + wow), b = get(1, cur - wow);
        const float cl = poleCoefL, ch = poleCoefH;
        float fa = lo[0].lp(b, cl), fbk = lo[1].lp(a, cl);
        fa -= hi[0].lp(fa, ch); fbk -= hi[1].lp(fbk, ch);
        buf[0][w] = std::tanh(in + fa * fb); buf[1][w] = std::tanh(fbk * fb + in * 0.12f);
        if (++w >= n) w = 0;
        l = a; r = b;
    }
    void setup() { slew = 1.f - std::exp(-1.f / (0.12f * fs)); poleCoefL = poleCoef(3600.f, fs); poleCoefH = poleCoef(140.f, fs); }
    void snap(float t) { cur = t; }
    void restart() { ph = 0; }
private:
    float get(int c, float d) const {
        float p = w - clampf(d, 2.f, n - 4.f); if (p < 0) p += n;
        if (!(p >= 0 && p < n)) p = 0; // never read outside the buffer
        const int i = static_cast<int>(p); const float f = p - i; const int j = i + 1 >= n ? 0 : i + 1;
        return buf[c][i] + f * (buf[c][j] - buf[c][i]);
    }
    std::vector<float> buf[2]; int n = 0, w = 0; float fs = 48000, cur = 10000, ph = 0, slew = 0, poleCoefL = 0, poleCoefH = 0;
    OnePole lo[2], hi[2];
};

// ---- hall: input diffusion into an eight-line feedback network -------------------------------------
class Hall {
public:
    void prepare(float sr) {
        fs = sr;
        static const float ap[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
        static const float dl[8] = { 37.3f, 43.7f, 53.1f, 61.9f, 71.3f, 79.7f, 89.9f, 101.3f };
        for (int i = 0; i < 4; ++i) { a[i].assign(static_cast<size_t>(ap[i] * 0.001f * sr) + 1, 0.f); ai[i] = 0; }
        for (int i = 0; i < 8; ++i) { len[i] = dl[i] * 0.001f * sr; d[i].assign(static_cast<size_t>(len[i]) + 64, 0.f); di[i] = 0; ph[i] = i / 8.f; }
        pre.assign(static_cast<size_t>(0.024f * sr) + 1, 0.f); pi = 0;
    }
    void clear() { for (auto& v : a) std::fill(v.begin(), v.end(), 0.f); for (auto& v : d) std::fill(v.begin(), v.end(), 0.f); std::fill(pre.begin(), pre.end(), 0.f); for (auto& f : damp) f.z = 0; lc.z = 0; }
    void restart() { for (int i = 0; i < 8; ++i) ph[i] = i / 8.f; }
    void set(float rt60, float tone) {
        for (int i = 0; i < 8; ++i) g[i] = std::pow(10.f, -3.f * (len[i] / fs) / rt60);
        c = poleCoef(900.f * std::exp2(tone * 3.6f), fs); ci = poleCoef(110.f, fs);
    }
    void run(float in, float& l, float& r) {
        in -= lc.lp(in, ci);
        float x = pre[pi]; pre[pi] = in; if (++pi >= pre.size()) pi = 0;
        for (int i = 0; i < 4; ++i) { float& s = a[i][ai[i]]; const float v = x - 0.66f * s; x = s + 0.66f * v; s = v; if (++ai[i] >= a[i].size()) ai[i] = 0; }
        float o[8], sum = 0;
        for (int i = 0; i < 8; ++i) {
            ph[i] += (0.11f + 0.037f * i) / fs; if (ph[i] >= 1) ph[i] -= 1;
            const float tri = 4.f * std::fabs(ph[i] - 0.5f) - 1.f;
            float p = di[i] - (len[i] + tri * 0.00022f * fs); const float n = static_cast<float>(d[i].size()); if (p < 0) p += n;
            if (!(p >= 0 && p < n)) p = 0;
            const int k = static_cast<int>(p); const int k2 = k + 1 >= static_cast<int>(n) ? 0 : k + 1; const float f = p - k;
            o[i] = damp[i].lp(d[i][k] + f * (d[i][k2] - d[i][k]), c) * g[i]; sum += o[i];
        }
        sum *= 0.25f; // Householder matrix
        for (int i = 0; i < 8; ++i) { d[i][di[i]] = o[i] - sum + x * (i & 1 ? -0.35f : 0.35f); if (++di[i] >= d[i].size()) di[i] = 0; }
        l = o[0] + o[2] - o[4] + o[6] - 0.4f * o[1]; r = o[1] - o[3] + o[5] + o[7] - 0.4f * o[0];
    }
private:
    std::vector<float> a[4], d[8], pre; size_t ai[4] {}, di[8] {}, pi = 0;
    float len[8] {}, g[8] {}, ph[8] {}, fs = 48000, c = 1, ci = 0; OnePole damp[8], lc;
};

// ---- the instrument ---------------------------------------------------------------------------------
class Engine {
public:
    static constexpr int kScope = 4096;

    Engine() { for (uint32_t i = 0; i < kParamInCount; ++i) p[i] = kInfo[i].def; }

    void prepare(double sr) {
        if (!(sr >= 8000 && sr <= 768000)) return; // not a usable sample rate
        fs = static_cast<float>(sr);
        bank.build(fs); echo.prepare(fs); echo.setup(); hall.prepare(fs);
        reset();
    }
    void reset() {
        nHeld = 0; bend = 0; modW = 0; expr = 1; env = 0; droneEnv = 0; ph = subPh = beatPh = 0; vibPh = 0; vibFade = 0;
        note = target = handNote(); vel = 0; smooth(1.f, true);
        for (auto& f : form) { f.clear(); }
        lpf[0].clear(); lpf[1].clear(); drv.clear(); echo.clear(); hall.clear(); echo.snap(delaySamples());
        post.z = 0; tick = 0; fromMidi = false; handSeen = p[kPitch];
    }
    // forget everything that could still hold a broken value, then start afresh
    void recover() {
        for (float& x : s) x = 0;
        ampT = aC = rC = inc = beatInc = jit = jitS = jitT = wan = wanS = wanT = slip = flut = crk = hum = droneLfo = lvl = peak = vN = hzNow = 0;
        trem = tremT = gain = makeup = postC = fMix = fComp = dOn = rOn = outG = 1;
        for (int i = 0; i < 3; ++i) dPh[i] = dInc[i] = 0;
        nz.clear(); dLp.clear(); echo.restart(); hall.restart(); reset();
    }
    void set(uint32_t i, float v) { if (i < kParamInCount && std::isfinite(v)) p[i] = clampf(v, kInfo[i].min, kInfo[i].max); }
    float get(uint32_t i) const { return p[i]; }
    void tempo(double bpm) { if (bpm > 20 && bpm < 999) beatSec = static_cast<float>(60.0 / bpm); }

    void midi(const uint8_t* d, uint32_t size) {
        if (size < 1) return;
        const uint8_t st = d[0] & 0xF0, a = size > 1 ? d[1] : 0, b = size > 2 ? d[2] : 0;
        if (st == 0x90 && b > 0) {
            remove(a); if (nHeld == 16) { for (int i = 1; i < 16; ++i) held[i - 1] = held[i]; --nHeld; }
            const bool fresh = nHeld == 0; held[nHeld++] = a; vel = b / 127.f; fromMidi = true;
            if (fresh) { vibFade = 0; if (env < 0.02f) note = a + bend; }
            handSeen = p[kPitch];
        } else if (st == 0x80 || (st == 0x90 && b == 0)) remove(a);
        else if (st == 0xE0) bend = (((b << 7) | a) - 8192) / 8192.f * 2.f;
        else if (st == 0xB0) {
            if (a == 1) modW = b / 127.f;
            else if (a == 11 || a == 2) expr = b / 127.f;
            else if (a == 120 || a == 123) nHeld = 0;
        }
    }

    void process(float* L, float* R, uint32_t n) {
        for (uint32_t i = 0; i < n; ++i) {
            if (--tick <= 0) { control(); tick = kBlock; }
            sample(L[i], R[i]);
            // last line of defence: never pass a broken value on, start afresh instead
            if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { L[i] = R[i] = 0; recover(); }
        }
    }

    float shownNote() const { return note; }
    float level() const { return lvl; }
    bool sounding() const { return env > 0.004f; }
    // last samples of the dry tone, read by the window without locking
    std::atomic<float> scope[kScope] {};
    std::atomic<uint32_t> scopePos { 0 };

private:
    static constexpr int kBlock = 16;

    void remove(uint8_t a) { int j = 0; for (int i = 0; i < nHeld; ++i) if (held[i] != a) held[j++] = held[i]; nHeld = j; }
    float handNote() const { return p[kLowNote] + p[kPitch] * p[kRange] * 12.f; }
    float delaySamples() const {
        float s = p[kDelTime] * 0.001f;
        if (p[kDelaySync] > 0.5f) s = kDivBeats[divIndex(p[kDelTime])] * beatSec;
        return clampf(s, 0.01f, 4.f) * fs;
    }
public:
    static int divIndex(float ms) {
        const auto& f = kInfo[kDelTime]; const float t = std::log(ms / f.min) / std::log(f.max / f.min);
        return static_cast<int>(clampf(t, 0.f, 0.999f) * kNumDiv);
    }
private:
    float snapped(float x) const {
        const float amt = p[kSnap]; if (amt <= 0.001f) return x;
        const int key = static_cast<int>(p[kKey] + .5f); const uint16_t mask = kScaleMask[static_cast<int>(p[kScale] + .5f)];
        float best = x, bd = 99; const int c = static_cast<int>(std::floor(x + 0.5f));
        for (int k = c - 3; k <= c + 3; ++k) {
            if (!((mask >> (((k - key) % 12 + 12) % 12)) & 1)) continue;
            // the note already reached holds on a little, so a shaky hand does not flip back and forth
            const float d = std::fabs(k - x) - (k == snapHold ? 0.12f : 0.f); if (d < bd) { bd = d; best = static_cast<float>(k); }
        }
        const_cast<Engine*>(this)->snapHold = static_cast<int>(best);
        return lerp(x, best, amt);
    }
    void smooth(float c, bool all = false) {
        for (uint32_t i = 0; i < kParamInCount; ++i) { s[i] += ((all ? 1.f : c)) * (p[i] - s[i]); if (!std::isfinite(s[i])) s[i] = p[i]; }
    }

    void control() {
        const float dt = kBlock / fs;
        smooth(1.f - std::exp(-dt / 0.012f));
        // --- which pitch, how loud
        const bool handVol = p[kMidiVol] > 0.5f;
        if (nHeld == 0 && std::fabs(p[kPitch] - handSeen) > 1e-4f) { fromMidi = false; handSeen = p[kPitch]; }
        if (nHeld == 0 && !handVol && p[kVolume] > 0.001f) fromMidi = false;
        const float hand = std::pow(clampf(p[kVolume], 0, 1), 1.6f);
        if (nHeld > 0) midiNote = held[nHeld - 1];
        target = fromMidi ? midiNote + bend : snapped(handNote()) + bend;
        float amp = fromMidi ? (handVol ? hand : (nHeld > 0 ? 0.12f + 0.88f * std::pow(vel, 1.4f) : 0.f)) : hand;
        ampT = amp * expr;
        if (env < 0.003f && ampT > 0) { if (!wasOn) { note = target; vN = 0; vibFade = 0; } wasOn = true; }
        if (env < 0.002f && ampT <= 0) wasOn = false;
        // --- glide: critically damped, so a jump becomes the S-curve of a moving arm
        const float w0 = 4.2f / (p[kGlide] * 0.001f + 0.002f);
        const int sub = 1 + static_cast<int>(w0 * dt * 2.f);
        for (int i = 0; i < sub; ++i) { const float h = dt / sub, acc = w0 * w0 * (target - note) - 2.f * w0 * vN; vN += acc * h; note += vN * h; }
        // --- vibrato grows once the hand rests, and is never quite even
        vibFade += (ampT > 0 ? dt / 0.45f : -dt / 0.3f); vibFade = clampf(vibFade, 0, 1);
        jitT -= dt; if (jitT <= 0) { jitT = 0.13f; jit = rng.bi(); }
        jitS += (jit - jitS) * (1.f - std::exp(-dt / 0.15f));
        vibPh += (s[kVibRate] * (1.f + 0.06f * jitS)) * dt; vibPh -= std::floor(vibPh);
        const float still = 1.f / (1.f + 0.035f * std::fabs(vN));
        const float depth = (s[kVibDepth] + modW * 70.f) * vibFade * still * (1.f + 0.18f * jitS);
        const float vib = std::sin(kTau * vibPh);
        // --- drift: slow wander plus the odd slip
        const float dr = s[kDrift];
        wanT -= dt; if (wanT <= 0) { wanT = 0.25f + 0.9f * rng.uni(); wan = rng.bi(); if (rng.uni() < dr * 0.30f) slip += rng.bi() * dr * 3.f; }
        wanS += (wan - wanS) * (1.f - std::exp(-dt / 0.35f)); slip *= std::exp(-dt / 0.11f);
        flut += (rng.bi() - flut) * (1.f - std::exp(-dt / 0.02f));
        const float off = wanS * (0.10f * dr + 0.65f * dr * dr) + slip + flut * dr * dr * 0.8f;
        const float hz = clampf(noteHz(note + depth * vib * 0.01f + off), 8.f, fs * 0.42f);
        inc = hz / fs; pk = bank.pick(hz, s[kWave]); pkSub = bank.pick(hz * 0.5f, 0.45f); hzNow = hz;
        // --- beat: a second transmitter that falls while the hand rises, as in a detuned heterodyne
        const float mid = noteHz(p[kLowNote] + p[kRange] * 6.f);
        beatInc = clampf(mid * mid / hz * (1.013f + 0.01f * wanS), 20.f, fs * 0.4f) / fs;
        // --- envelope rates
        aC = 1.f - std::exp(-1.f / (p[kAttack] * 0.001f / 2.6f * fs)); rC = 1.f - std::exp(-1.f / (p[kRelease] * 0.001f / 4.f * fs));
        droneC = 1.f - std::exp(-1.f / ((ampT > 0 ? 0.9f : 1.6f) * fs));
        tremT = 1.f + 0.10f * vib * clampf(depth / 60.f, 0, 1) + flut * dr * 0.25f;
        // --- body: from "oo" when soft to "ah" when loud
        const float open = clampf(env * 1.2f, 0, 1);
        static const float oo[3] = { 340, 720, 2500 }, ah[3] = { 780, 1220, 2850 };
        for (int i = 0; i < 3; ++i) form[i].set(lerp(oo[i], ah[i], open), i == 0 ? 3.2f : i == 1 ? 4.5f : 6.f, fs);
        // --- drive
        const float d = s[kDrive]; gain = 0.35f * std::pow(10.f, d * 1.75f); bias = 0.12f + 0.32f * d;
        // measured loudness of the overdrive, evened out so that Drive changes the tone and not the level
        static const float even[6] = { -4.3f, -6.2f, -6.9f, -4.9f, -1.6f, 2.6f };
        const float dx = clampf(d, 0.f, 0.9999f) * 5.f; const int di = static_cast<int>(dx);
        makeup = std::pow(10.f, lerp(even[di], even[di + 1], dx - di) / 20.f) / (0.62f * std::pow(gain / 0.35f, 0.62f)); postC = poleCoef(lerp(16000.f, 6500.f, clampf(d * 1.15f, 0, 1)), fs);
        // --- filter
        const bool fOn = p[kFilterOn] > 0.5f; fMix += ((fOn ? 1.f : 0.f) - fMix) * 0.02f;
        const float track = std::exp2((note - 60.f) / 12.f * 0.35f);
        const float fc = clampf(s[kCutoff] * track, 40.f, fs * 0.45f);
        lpf[0].set(fc, 0.62f, fs); lpf[1].set(fc, 0.75f + std::pow(s[kReso], 1.6f) * 11.f, fs); fComp = 1.f / (1.f + 0.9f * s[kReso]);
        nz.set(clampf(hz * 3.f, 500.f, 7000.f), 0.8f, fs);
        // --- drone: key note and fifth, low down
        const float base = noteHz(24.f + p[kKey] + (p[kKey] < 4 ? 12.f : 0.f));
        droneLfo += 0.07f * dt; droneLfo -= std::floor(droneLfo);
        dInc[0] = base * (1.f + 0.0011f * std::sin(kTau * droneLfo)) / fs; dInc[1] = base * 1.0043f / fs; dInc[2] = base * 1.4983f / fs;
        for (int i = 0; i < 3; ++i) dPk[i] = bank.pick(dInc[i] * fs, i == 2 ? 0.45f : 0.72f);
        dLp.set(240.f + 260.f * (0.5f + 0.5f * std::sin(kTau * droneLfo * 3.f)), 0.9f, fs);
        // --- space
        dTime = delaySamples();
        const float don = p[kDelayOn] > 0.5f ? 1.f : 0.f, ron = p[kReverbOn] > 0.5f ? 1.f : 0.f;
        dOn += (don - dOn) * 0.02f; rOn += (ron - rOn) * 0.02f;
        hall.set(s[kRevSize], s[kRevTone]); outG = 0.5f * std::pow(10.f, s[kOutput] / 20.f);
        lvl += (peak - lvl) * (peak > lvl ? 0.4f : 0.006f); peak = 0;
    }

    void sample(float& L, float& R) {
        env += (ampT - env) * (ampT > env ? aC : rC); if (env < 1e-6f) env = 0;
        trem += (tremT - trem) * 0.01f;
        ph += inc; if (ph >= 1) ph -= 1;
        float x = bank.read(pk, ph);
        if (s[kSub] > 0.001f) { subPh += inc * 0.5f; if (subPh >= 1) subPh -= 1; x = x * (1.f - 0.25f * s[kSub]) + bank.read(pkSub, subPh) * s[kSub] * 0.95f; }
        // body resonances
        const float v = s[kVoice];
        const float fm = form[0].bp(x) * 1.5f + form[1].bp(x) * 1.25f + form[2].bp(x) * 0.8f;
        x = x * (1.f - 0.72f * v) + fm * v * 1.1f;
        if (s[kBeat] > 0.001f) {
            beatPh += beatInc; if (beatPh >= 1) beatPh -= 1;
            const float b = std::sin(kTau * beatPh), am = s[kBeat];
            x = x * (1.f - 0.55f * am) + am * (x * b * 1.35f + b * 0.10f);
        }
        // noise: breath of the tubes, a trace of mains hum, a crackle when it gets bad
        const float nA = s[kNoise];
        if (nA > 0.001f) {
            const float w = rng2.bi(); float y = nz.bp(w) * 0.55f;
            if (nA > 0.2f && rng2.uni() < 0.0006f * nA * 48000.f / fs) crk = rng2.bi() * 1.4f;
            crk *= 0.90f; hum += 50.f / fs; if (hum >= 1) hum -= 1;
                        const float wind = std::max(0.f, nA - 0.5f) * 2.f; // upper half of the knob: the tone gives way to wind
            y += crk + 0.16f * nA * (1.f - wind) * (1.f - wind) * std::tanh(3.f * std::sin(kTau * hum));
            x = x * (1.f - 0.88f * wind) + (y * nA * nA * 1.1f + y * nA * 0.10f) * (1.f + 5.f * wind);
        }
        const float touch = 0.45f + 0.55f * clampf(env, 0.f, 1.f); // playing louder drives harder
        x = drv.run(x * touch, gain, bias) * makeup / touch * 1.9f;
        x = post.lp(x, postC);
        const float f = lpf[1].lp(lpf[0].lp(x)) * fComp; x = lerp(x, f, fMix);
        x *= env * trem;
        const uint32_t sp = scopePos.load(std::memory_order_relaxed);
        scope[sp & (kScope - 1)].store(x, std::memory_order_relaxed); scopePos.store(sp + 1, std::memory_order_release);
        // drone
        droneEnv += ((ampT > 0 ? 1.f : 0.f) - droneEnv) * droneC;
        float dro = 0;
        if (s[kDrone] > 0.001f && droneEnv > 1e-4f) {
            for (int i = 0; i < 3; ++i) { dPh[i] += dInc[i]; if (dPh[i] >= 1) dPh[i] -= 1; dro += bank.read(dPk[i], dPh[i]) * (i == 2 ? 0.55f : 0.8f); }
            dro = dLp.lp(std::tanh(dro * 1.4f)) * droneEnv * s[kDrone] * 0.55f;
        }
        const float dry = x + dro;
        float dl, dr; echo.run(dry * dOn, dTime, s[kDelFb] * 0.93f, dl, dr);
        const float dm = s[kDelMix] * 1.1f; float l = dry + dl * dm, r = dry + dr * dm;
        float hl, hr; hall.run((l + r) * 0.5f * rOn, hl, hr);
        const float rm = s[kRevMix]; l = l * (1.f - 0.45f * rm) + hl * rm * 0.95f; r = r * (1.f - 0.45f * rm) + hr * rm * 0.95f;
        L = limit(l * outG); R = limit(r * outG);
        const float m = std::max(std::fabs(L), std::fabs(R)); if (m > peak) peak = m;
    }
    static float limit(float x) { // straight up to -4 dBFS, then rounds off below -0.2 dBFS
        const float a = std::fabs(x), t = 0.63f, c = 0.977f; if (a <= t) return x;
        return std::copysign(t + (c - t) * std::tanh((a - t) / (c - t)), x);
    }

    float p[kParamInCount], s[kParamInCount] {};
    float fs = 48000, beatSec = 0.5f;
    WaveBank bank; Drive drv; Echo echo; Hall hall; Svf form[3], lpf[2], nz, dLp; OnePole post; Rng rng, rng2 { 0x1953u };
    uint8_t held[16] {}; int nHeld = 0, tick = 0, snapHold = -999; bool fromMidi = false, wasOn = false;
    float bend = 0, modW = 0, expr = 1, vel = 0, midiNote = 60, handSeen = 0;
    float note = 60, vN = 0, target = 60, env = 0, ampT = 0, aC = 0, rC = 0, trem = 1, tremT = 1, hzNow = 0;
    float ph = 0, inc = 0, subPh = 0, beatPh = 0, beatInc = 0, vibPh = 0, vibFade = 0, jit = 0, jitS = 0, jitT = 0;
    float wan = 0, wanS = 0, wanT = 0, slip = 0, flut = 0, gain = 1, bias = 0, makeup = 1, postC = 1, fMix = 1, fComp = 1;
    float crk = 0, hum = 0, droneEnv = 0, droneC = 0, droneLfo = 0, dPh[3] {}, dInc[3] {}, dTime = 1000, dOn = 1, rOn = 1, outG = 1, peak = 0, lvl = 0;
    WaveBank::Pick pk {}, pkSub {}, dPk[3] {};
};

} // namespace t53
