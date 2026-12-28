// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
#ifdef _WIN32
#include "KontrolPicture.hpp"
#include "KontrolAssets.hpp"
#include "UiAssets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "../dpf/dgl/src/nanovg/stb_image.h"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../dpf/dgl/src/nanovg/stb_truetype.h"
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
namespace t53kontrol {
namespace {
constexpr int W = 1280, H = 212;
constexpr float K = 1280.f / 1811.f; // pixels per unit of the drawing (design/kontrol_layout.py)
struct Rgb { float r, g, b; };
struct Pt { float x, y, a; }; // a: opacity at this point
constexpr Rgb kInk { 42, 36, 30 }, kRed { 190, 58, 44 }, kSilk { 120, 108, 92 };
constexpr float kPi = 3.14159265f;
float clamp01(float x) { return std::min(1.f, std::max(0.f, x)); }

struct Canvas {
    std::vector<float> p;
    Canvas() : p(size_t(W * H * 3), 0.f) {
        int w = 0, h = 0, n = 0; if (stbi_uc* d = stbi_load_from_memory(t53assets::img_kontrol, int(sizeof t53assets::img_kontrol), &w, &h, &n, 3)) { if (w == W && h == H) for (size_t i = 0; i < p.size(); ++i) p[i] = d[i]; stbi_image_free(d); }
    }
    void blend(int x, int y, Rgb c, float a) { if (x < 0 || y < 0 || x >= W || y >= H || a <= 0) return; float* q = &p[size_t((y * W + x) * 3)]; q[0] += (c.r - q[0]) * a; q[1] += (c.g - q[1]) * a; q[2] += (c.b - q[2]) * a; }
    void screen(int x, int y, Rgb c, float a) { if (x < 0 || y < 0 || x >= W || y >= H || a <= 0) return; float* q = &p[size_t((y * W + x) * 3)]; q[0] = 255 - (255 - q[0]) * (1 - c.r * a / 255); q[1] = 255 - (255 - q[1]) * (1 - c.g * a / 255); q[2] = 255 - (255 - q[2]) * (1 - c.b * a / 255); }
    // calls f(x, y, distance, opacity) for every pixel closer than "reach" to the line through all points
    template <class F> void along(const std::vector<Pt>& l, float reach, F f) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (const Pt& q : l) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); }
        const int ax = std::max(0, int(x0 - reach)), bx = std::min(W - 1, int(x1 + reach) + 1), ay = std::max(0, int(y0 - reach)), by = std::min(H - 1, int(y1 + reach) + 1);
        if (ax > bx || ay > by) return; const int w = bx - ax + 1, h = by - ay + 1; std::vector<float> d(size_t(w * h), 1e9f), o(size_t(w * h), 0.f);
        for (size_t i = 1; i < l.size(); ++i) {
            const Pt &a = l[i - 1], &b = l[i]; const float dx = b.x - a.x, dy = b.y - a.y, len = std::max(1e-6f, dx * dx + dy * dy);
            for (int y = std::max(ay, int(std::min(a.y, b.y) - reach)); y <= std::min(by, int(std::max(a.y, b.y) + reach) + 1); ++y)
                for (int x = std::max(ax, int(std::min(a.x, b.x) - reach)); x <= std::min(bx, int(std::max(a.x, b.x) + reach) + 1); ++x) {
                    const float px = x + .5f, py = y + .5f, t = clamp01(((px - a.x) * dx + (py - a.y) * dy) / len), q = std::hypot(px - a.x - t * dx, py - a.y - t * dy);
                    const size_t n = size_t((y - ay) * w + x - ax); if (q < d[n]) { d[n] = q; o[n] = a.a + (b.a - a.a) * t; }
                }
        }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const size_t n = size_t(y * w + x); if (d[n] < reach) f(ax + x, ay + y, d[n], o[n]); }
    }
    void line(const std::vector<Pt>& l, float width, Rgb c) { along(l, width / 2 + 1, [&](int x, int y, float d, float a) { blend(x, y, c, a * clamp01(width / 2 + .5f - d) * std::min(1.f, width)); }); }
    // straight upright or level line without rounded ends
    void rule(float x0, float y0, float x1, float y1, float width, Rgb c, float a) {
        if (x0 == x1) { x0 -= width / 2; x1 += width / 2; } else { y0 -= width / 2; y1 += width / 2; }
        for (int y = int(y0); y <= int(y1); ++y) for (int x = int(x0); x <= int(x1); ++x) blend(x, y, c, a * clamp01(std::min(x + 1.f, x1) - std::max(float(x), x0)) * clamp01(std::min(y + 1.f, y1) - std::max(float(y), y0)));
    }
    void ring(float cx, float cy, float r, float width, Rgb c) { for (int y = int(cy - r - 2); y <= int(cy + r + 2); ++y) for (int x = int(cx - r - 2); x <= int(cx + r + 2); ++x) { const float d = std::hypot(x + .5f - cx, y + .5f - cy); blend(x, y, c, clamp01(r + .5f - d) * (width > 0 ? clamp01(d - (r - width) + .5f) : 1.f)); } }
};

struct Font {
    stbtt_fontinfo f {}; bool ok; float s = 1; int asc = 0, desc = 0;
    explicit Font(const unsigned char* d) : ok(stbtt_InitFont(&f, d, 0) != 0) { int gap; if (ok) stbtt_GetFontVMetrics(&f, &asc, &desc, &gap); }
    void size(float px) { if (ok) s = stbtt_ScaleForMappingEmToPixels(&f, px); }
    static std::vector<int> points(const std::string& t) { // UTF-8
        std::vector<int> r; for (size_t i = 0; i < t.size();) { const unsigned char c = static_cast<unsigned char>(t[i++]); int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0, v = n == 3 ? c & 7 : n == 2 ? c & 15 : n == 1 ? c & 31 : c; while (n-- && i < t.size()) v = v << 6 | (static_cast<unsigned char>(t[i++]) & 63); r.push_back(v); } return r;
    }
    // draws left-aligned around the middle line y and returns the width; without a canvas it only measures
    float text(Canvas* c, float x, float y, const std::string& t, Rgb col) const {
        if (!ok) return 0; const float x0 = x, base = y + (asc + desc) * s / 2; int last = 0;
        for (const int cp : points(t)) {
            const int g = stbtt_FindGlyphIndex(&f, cp); if (last) x += stbtt_GetGlyphKernAdvance(&f, last, g) * s; last = g;
            if (c) { const float fx = x - std::floor(x), fy = base - std::floor(base); int a, b, d, e; stbtt_GetGlyphBitmapBoxSubpixel(&f, g, s, s, fx, fy, &a, &b, &d, &e); const int w = d - a, h = e - b;
                if (w > 0 && h > 0) { std::vector<unsigned char> m(size_t(w * h)); stbtt_MakeGlyphBitmapSubpixel(&f, m.data(), w, h, w, s, s, fx, fy, g); for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) c->blend(int(std::floor(x)) + a + i, int(std::floor(base)) + b + j, col, m[size_t(j * w + i)] / 255.f); } }
            int adv, lsb; stbtt_GetGlyphHMetrics(&f, g, &adv, &lsb); x += adv * s;
        }
        return x - x0;
    }
};
// one period in the character of the settings: pure at the left end of Wave, fuller towards the right
float shape(float x, const Look& k) { float y = 0; for (int n = 1; n < 9; ++n) y += std::sin(2 * kPi * n * x) * std::pow(.12f + .75f * k.wave, float(n - 1)) / (1 + .25f * n * (1 - k.voice)); return std::tanh(y * (1 + 3 * k.drive)); }
}

std::string picture(const Look& k) {
    Canvas c; Font font(t53assets::font_jost), bold(t53assets::font_jost_bold);
    { // preset window
        const float x = 132 * K, y = 216 * K, w = 290 * K, h = 42 * K; float size = 27; bold.size(size * K);
        while (size > 10 && bold.text(nullptr, 0, 0, k.name, kInk) > w - 34 * K) bold.size(--size * K);
        bold.text(&c, x + 14 * K, y + h / 2, k.name, kInk);
    }
    const float x = 640 * K, y = 143 * K, w = 1000 * K, h = 118 * K, top = y + 25 * K; const int semis = std::max(12, k.octaves * 12);
    font.size(17 * K); bold.size(18 * K);
    for (int i = 1; i < 5; ++i) { const float yy = top + (h - 25 * K) * i / 5; c.rule(x, yy, x + w, yy, 1, kSilk, .27f); }
    c.rule(x, top, x + w, top, 1, kSilk, .51f);
    for (int s = 0; s <= semis; ++s) { // note scale on the chart
        const int n = k.low + s, q = n % 12; const bool oct = q == 0; const float px = x + w * s / semis; static const char kLetters[] = "CCDDEFFGGAAB";
        if (s > 0 && s < semis) c.rule(px, oct ? y : top, px, y + h, oct ? 1.5f : 1.f, kSilk, oct ? .82f : .37f);
        if (s < semis && (q == 0 || q == 2 || q == 4 || q == 5 || q == 7 || q == 9 || q == 11) && (oct || k.octaves <= 3)) {
            const std::string t = oct ? "C" + std::to_string(n / 12 - 1) : std::string(1, kLetters[q]); const Font& f = oct ? bold : font;
            if (px + 6 * K + f.text(nullptr, 0, 0, t, kInk) < x + w) f.text(&c, px + 6 * K, y + 13 * K, t, oct ? kInk : kSilk);
        }
    }
    { // a hand moving over the chart
        std::vector<Pt> l; for (int i = 0; i <= 160; ++i) { const float u = i / 160.f; l.push_back({ x + w * (.12f + .55f * u), top + (h - 25 * K) * (.52f - .34f * std::sin(2.1f * kPi * u + .5f) * (1 - .25f * u)), (20 + 220 * std::pow(u, 1.3f)) / 255 }); }
        c.line(l, 2.5f, kRed); const float px = l.back().x, py = l.back().y; c.rule(px, y, px, y + h, 1.5f, kRed, .78f); c.ring(px, py, 8 * K, 2, kRed); c.ring(px, py, 2.5f, 0, kRed);
    }
    { // scope
        const float cx = 520 * K, cy = 203 * K, r = 60 * K * .9f; const Rgb grid { 10, 36, 22 };
        for (int i = -3; i <= 3; ++i) { const float q = i * r / 4, l = std::sqrt(r * r - q * q); for (int n = int(-l); n <= int(l); ++n) { c.screen(int(cx + q), int(cy) + n, grid, 1); c.screen(int(cx) + n, int(cy + q), grid, 1); } }
        float v[201], m = 1e-3f; for (int i = 0; i <= 200; ++i) { v[i] = shape(3 * i / 200.f, k); m = std::max(m, std::fabs(v[i])); }
        std::vector<Pt> l; for (int i = 0; i <= 200; ++i) l.push_back({ cx - r * .86f + r * 1.72f * i / 200, cy - v[i] / m * r * .62f * std::min(1.f, 6.f * std::min(i, 200 - i) / 200 + .15f), 1 });
        c.along(l, 14, [&](int px, int py, float d, float) { const float s = 3 * 1.41421f; c.screen(px, py, { 40, 170, 90 }, .5f * (std::erf((3 - d) / s) + std::erf((3 + d) / s))); });
        c.along(l, 3, [&](int px, int py, float d, float) { c.screen(px, py, { 170, 255, 200 }, clamp01(1.75f - d)); });
    }
    std::vector<unsigned char> out(c.p.size()); for (size_t i = 0; i < out.size(); ++i) out[i] = static_cast<unsigned char>(std::min(255.f, std::max(0.f, c.p[i] + .5f)));
    std::string file; stbi_write_png_to_func([](void* to, void* d, int n) { static_cast<std::string*>(to)->append(static_cast<const char*>(d), size_t(n)); }, &file, W, H, 3, out.data(), W * 3); return file;
}
}
#endif
