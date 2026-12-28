// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - window. The instrument is a Blender render, everything that moves is drawn on top.
#include "DistrhoUI.hpp"
#include "Theremin53Plugin.hpp"
#include "Tips.hpp"
#include "SystemLanguage.hpp"
#include "UiAssets.hpp"
#include "UserPresets.hpp"
#include <chrono>
#include <cstdio>
#include <deque>
#include <string>
START_NAMESPACE_DISTRHO
using DGL_NAMESPACE::Color; using DGL_NAMESPACE::NanoImage;
namespace {
struct Rect { float x, y, w, h; bool has(float a, float b) const { return a >= x && a <= x + w && b >= y && b <= y + h; } };
#include "UiLayout.hpp"
const Color kInk(43, 34, 27), kPaper(226, 214, 184), kSilk(228, 217, 190), kDim(158, 148, 128), kRed(178, 52, 36), kPhos(150, 236, 172);
}
class Theremin53UI : public UI {
    enum Popup { pNone, pPreset, pKey, pScale, pSave };
    using Clock = std::chrono::steady_clock;
    struct Pt { float x, y; float age; };
public:
    Theremin53UI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT) {
        using namespace t53assets;
        font = createFontFromMemory("jost", font_jost, sizeof font_jost, false); bold = createFontFromMemory("jostb", font_jost_bold, sizeof font_jost_bold, false);
        case_ = createImageFromMemory(img_case, sizeof img_case, 0); hot = createImageFromMemory(img_hot, sizeof img_hot, 0);
        knobs = createImageFromMemory(img_knobs, sizeof img_knobs, 0); toggles = createImageFromMemory(img_toggles, sizeof img_toggles, 0);
        for (uint32_t i = 0; i < kParamInCount; ++i) v[i] = i < 2 ? kInfo[i].def : kPresets[0].v[i - 2];
        german = t53SystemIsGerman(); if (const char* l = std::getenv("T53_LANG")) german = l[0] == 'd';
        user = t53user::loadAll();
        if (const char* o = std::getenv("T53_OPEN")) { popup = o[0] == 'p' ? pPreset : o[0] == 's' ? pSave : o[0] == 'k' ? pScale : pNone; if (o[0] == 't') { tipId = std::atoi(o + 1); tipOn = true; } }
        if (auto* p = plugin()) { remoteSeen = p->remoteLoads(); p->used(); }
        double s = getScaleFactor(); if (const char* z = std::getenv("T53_SIZE")) s = std::atof(z); if (s < 0.5 || s > 4) s = 1; 
        setGeometryConstraints(uint(660), uint(432), true); if (s != 1) setSize(uint(DISTRHO_UI_DEFAULT_WIDTH * s), uint(DISTRHO_UI_DEFAULT_HEIGHT * s));
    }
protected:
    void parameterChanged(uint32_t i, float x) override { if (i < kParamInCount) { v[i] = x; repaint(); } else if (i == kOutNote) note = x; else level = x; }
    void programLoaded(uint32_t i) override { if (i < kNumPresets) { for (uint32_t k = 2; k < kParamInCount; ++k) v[k] = kPresets[i].v[k - 2]; presetName = kPresets[i].name; repaint(); } }
    void stateChanged(const char* k, const char* x) override { if (!std::strcmp(k, "preset") && x) { presetName = x; repaint(); } }

    void uiIdle() override {
        if (auto* p = plugin()) if (remoteSeen != p->remoteLoads()) { remoteSeen = p->remoteLoads(); presetName = p->soundName(); repaint(); } // chosen on a Kontrol keyboard
        const auto now = Clock::now(); const float dt = t53::clampf(std::chrono::duration<float>(now - last).count(), 0.001f, 0.1f); last = now;
        glow += (t53::clampf(level * 3.6f, 0, 1) - glow) * (1 - std::exp(-dt / (level * 3.6f > glow ? 0.05f : 0.35f)));
        for (auto& p : trail) p.age += dt;
        while (!trail.empty() && trail.front().age > 1.6f) trail.pop_front();
        on = level > 0.004f; if (on) { const float x = noteX(note), y = levelY(); if (trail.empty() || std::hypot(trail.back().x - x, trail.back().y - y) > 1.2f) trail.push_back({ x, y, 0 }); }
        if (!tipOn && tipId >= 0 && std::chrono::duration<float>(now - tipSince).count() > 0.6f) { tipOn = true; repaint(); }
        if (on || wasOn || !trail.empty() || glow > 0.01f) repaint();
        wasOn = on;
    }

    // ---------------------------------------------------------------- drawing
    void onNanoDisplay() override {
        const float W = getWidth(), H = getHeight(); sc = std::min(W / kW, H / kH); ox = (W - kW * sc) / 2; oy = (H - kH * sc) / 2;
        beginPath(); rect(0, 0, W, H); fillColor(Color(24, 28, 29)); fill();
        save(); translate(ox, oy); scale(sc, sc);
        image(case_, 0, 0, kW, kH, 1);
        if (glow > 0.01f) image(hot, kGlow.x, kGlow.y, kGlow.w, kGlow.h, glow);
        drawChart(); drawScope(); drawPreset();
        for (const auto& g : kGroups) {
            const float tx = g.x + (g.toggle ? 32 : g.x < 120 && g.y < 500 ? 14 : 6);
            text(bold, 14.5f, tx, g.y, g.name, kSilk, ALIGN_LEFT | ALIGN_MIDDLE);
            float b = tx + textW(bold, 14.5f, g.name) + 9, e = g.x + g.w - (g.sync ? 70 : 6);
            if (e > b) { beginPath(); moveTo(b, g.y); lineTo(e, g.y); strokeColor(Color(158, 148, 128, .45f)); strokeWidth(1); stroke(); }
        }
        for (const auto& k : kKnobs) drawKnob(k);
        for (const auto& t : kToggles) {
            const int f = v[t.id] > .5f ? 1 : 0; const float S = kToggleSprite;
            beginPath(); ellipse(t.x + 1.5f, t.y + 3, 10, 10); fillPaint(radialGradient(t.x + 1.5f, t.y + 3, 5, 12, Color(0, 0, 0, .5f), Color(0, 0, 0, 0.f))); fill();
            beginPath(); rect(t.x - S / 2, t.y - S / 2, S, S); fillPaint(imagePattern(t.x - S / 2 - f * S, t.y - S / 2, S * 2, S, 0, toggles, 1)); fill();
        }
        text(font, 13, kSyncText.x, kSyncText.y, "Sync", v[kDelaySync] > .5f ? kSilk : kDim, ALIGN_LEFT | ALIGN_MIDDLE);
        text(font, 13, kMidiText.x, kMidiText.y - 7, "MIDI volume", kSilk, ALIGN_LEFT | ALIGN_MIDDLE);
        text(font, 12, kMidiText.x, kMidiText.y + 7, v[kMidiVol] > .5f ? "from hand" : "from keys", Color(205, 198, 176), ALIGN_LEFT | ALIGN_MIDDLE);
        window(kKeyWin, kKeyNames[int(v[kKey] + .5f)]); window(kScaleWin, kScaleNames[int(v[kScale] + .5f)]);
        text(bold, 15, kHelp.x + kHelp.w / 2, kHelp.y + kHelp.h / 2, "?", kSilk);
        drawPopup(); drawTip();
        restore();
    }
    void image(const NanoImage& im, float x, float y, float w, float h, float a) { beginPath(); rect(x, y, w, h); fillPaint(imagePattern(x, y, w, h, 0, im, a)); fill(); }
    void text(FontId f, float size, float x, float y, const char* t, Color c, int al = ALIGN_CENTER | ALIGN_MIDDLE) { fontFaceId(f); fontSize(size); textLetterSpacing(.2f); textAlign(al); fillColor(c); NanoVG::text(x, y, t, nullptr); }
    float textW(FontId f, float size, const char* t) { fontFaceId(f); fontSize(size); textLetterSpacing(.2f); textAlign(ALIGN_LEFT | ALIGN_MIDDLE); DGL_NAMESPACE::Rectangle<float> b; return textBounds(0, 0, t, nullptr, b); }
    void window(const Rect& r, const char* t) { inner(r); text(font, 12.5f, r.x + r.w / 2, r.y + r.h / 2, t, kInk); }
    void inner(const Rect& r) { beginPath(); rect(r.x, r.y, r.w, 7); fillPaint(linearGradient(0, r.y, 0, r.y + 7, Color(30, 22, 14, .42f), Color(30, 22, 14, 0.f))); fill(); }

    float noteX(float n) const { return kField.x + (n - v[kLowNote]) / (v[kRange] * 12.f) * kField.w; }
    float volY(float a) const { return kField.y + kField.h - 14 - a * (kField.h - 42); }
    float levelY() const { return volY(drag == kHandDrag || v[kVolume] > .001f ? v[kVolume] : t53::clampf(std::pow(level * 2.f, .62f), 0, 1)); }

    void drawChart() {
        const Rect& f = kField; save(); scissor(f.x, f.y, f.w, f.h);
        const int lo = int(v[kLowNote] + .5f), n = int(v[kRange] + .5f) * 12, key = int(v[kKey] + .5f); const uint16_t mask = kScaleMask[int(v[kScale] + .5f)];
        const float w = f.w / n; const bool scaleOn = v[kScale] > .5f; static const int black[12] = { 0,1,0,1,0,0,1,0,1,0,1,0 };
        if (scaleOn) for (int i = 0; i <= n; ++i) if ((mask >> (((lo + i - key) % 12 + 12) % 12)) & 1) { beginPath(); rect(f.x + (i - .32f) * w, f.y + 26, w * .64f, f.h - 26); fillColor(Color(122, 92, 52, (lo + i - key) % 12 == 0 ? .20f : .10f)); fill(); }
        for (int i = 0; i <= n; ++i) {
            const int k = (lo + i) % 12; const float x = f.x + i * w; const bool c = k == 0;
            beginPath(); moveTo(x, f.y + (c ? 0 : black[k] ? 38 : 26)); lineTo(x, f.y + f.h); strokeColor(Color(78, 56, 36, c ? .75f : black[k] ? .20f : .40f)); strokeWidth(c ? 1.4f : .8f); stroke();
            const bool room = n <= 36 || (n <= 48 && !black[k] && (k == 0 || k == 7 || k == 4)) || c;
            if (room && !black[k] && i < n) { char b[8]; std::snprintf(b, sizeof b, c ? "%s%d" : "%s", kKeyNames[k], (lo + i) / 12 - 1); text(c ? bold : font, c ? 14 : 12, x + 4, f.y + 14, b, c ? kInk : Color(43, 34, 27, .72f), ALIGN_LEFT | ALIGN_MIDDLE); }
        }
        for (int i = 0; i <= 4; ++i) { const float y = volY(i / 4.f); beginPath(); moveTo(f.x, y); lineTo(f.x + f.w, y); strokeColor(Color(78, 56, 36, i == 0 || i == 4 ? .5f : .22f)); strokeWidth(.8f); stroke(); }
        // ink trace of the last movement
        for (size_t i = 1; i < trail.size(); ++i) { const auto &a = trail[i - 1], &b = trail[i]; if (b.age > a.age || a.age - b.age > .25f) continue; beginPath(); moveTo(a.x, a.y); lineTo(b.x, b.y); lineCap(ROUND); strokeColor(Color(178, 52, 36, t53::clampf(1.f - b.age / 1.6f, 0, 1) * .75f)); strokeWidth(2.2f); stroke(); }
        const bool live = on || drag == kHandDrag; const float hx = f.x + v[kPitch] * f.w;
        const float x = live ? noteX(note) : hx, y = live ? levelY() : volY(v[kVolume]); const Color c = live ? kRed : Color(120, 86, 62, .55f);
        beginPath(); moveTo(x + 2.5f, f.y + 24); lineTo(x + 2.5f, f.y + f.h); strokeColor(Color(40, 25, 10, .22f)); strokeWidth(2.5f); stroke(); // needle shadow
        beginPath(); moveTo(x, f.y); lineTo(x, f.y + f.h); strokeColor(c); strokeWidth(1.4f); stroke();
        beginPath(); ellipse(x, y, 7.5f, 7.5f); strokeColor(c); strokeWidth(1.8f); stroke(); if (live) { beginPath(); ellipse(x, y, 3, 3); fillColor(c); fill(); }
        if (live) { char b[24]; const int q = int(std::floor(note + .5f)); std::snprintf(b, sizeof b, "%s%d %+d ct", kKeyNames[((q % 12) + 12) % 12], q / 12 - 1, int(std::lround((note - q) * 100)));
            const float tw = textW(bold, 13, b) + 14; float tx = x + 12; if (tx + tw > f.x + f.w - 4) tx = x - 12 - tw; const float ty = t53::clampf(y - 11, f.y + 28, f.y + f.h - 26);
            beginPath(); roundedRect(tx, ty, tw, 21, 3); fillColor(Color(43, 34, 27, .92f)); fill(); text(bold, 13, tx + 7, ty + 10.5f, b, kPaper, ALIGN_LEFT | ALIGN_MIDDLE); }
        // frame shadow and a faint reflection make it sit behind glass
        beginPath(); rect(f.x, f.y, f.w, 14); fillPaint(linearGradient(0, f.y, 0, f.y + 14, Color(30, 20, 10, .42f), Color(30, 20, 10, 0.f))); fill();
        beginPath(); rect(f.x, f.y, 10, f.h); fillPaint(linearGradient(f.x, 0, f.x + 10, 0, Color(30, 20, 10, .32f), Color(30, 20, 10, 0.f))); fill();
        beginPath(); moveTo(f.x + f.w * .60f, f.y); lineTo(f.x + f.w * .78f, f.y); lineTo(f.x + f.w * .64f, f.y + f.h); lineTo(f.x + f.w * .46f, f.y + f.h); closePath(); fillPaint(linearGradient(0, f.y, 0, f.y + f.h, Color(255, 255, 255, .10f), Color(255, 255, 255, .02f))); fill();
        resetScissor(); restore();
    }

    void drawScope() {
        const float cx = kScopeX, cy = kScopeY, r = kScopeR - 3; 
        beginPath(); ellipse(cx, cy, r, r); fillPaint(radialGradient(cx, cy, r * .1f, r, Color(40, 92, 62, .22f + .22f * glow), Color(8, 22, 14, .10f))); fill();
        for (int i = -4; i <= 4; ++i) { const float d = i * r / 5, l = std::sqrt(r * r - d * d) - 3; beginPath(); moveTo(cx + d, cy - l); lineTo(cx + d, cy + l); moveTo(cx - l, cy + d); lineTo(cx + l, cy + d); strokeColor(Color(150, 200, 165, i ? .10f : .24f)); strokeWidth(.8f); stroke(); }
        constexpr int N = 200; float y[N + 1] {}; auto* pl = plugin();
        if (pl && on) {
            constexpr int S = t53::Engine::kScope; const uint32_t p = pl->eng.scopePos.load(std::memory_order_acquire); std::vector<float> b(S - 64);
            const int M = int(b.size()); for (int i = 0; i < M; ++i) b[i] = pl->eng.scope[(p - M + i) & (S - 1)].load(std::memory_order_relaxed);
            const float per = float(getSampleRate()) / t53::noteHz(note); const float span = t53::clampf(per * (note < 50 ? 2.f : 3.f), 60.f, M * .6f);
            // start on the steepest upward crossing so the picture stands still
            const int back = int(per * .25f); int st = back; float best = -1; const int lim = std::max(1, std::min(int(M - span - 2), int(per * 1.3f) + back + 2)); for (int i = back + 1; i < lim; ++i) if (b[i - 1] < 0 && b[i] >= 0) { const int q = std::max(1, int(per * .02f)); const float s = b[std::min(M - 1, i + q)] - b[std::max(0, i - q)]; if (s > best) { best = s; st = i; } }
            float mx = .02f; for (float x : b) mx = std::max(mx, std::fabs(x)); gainS += (.80f / std::max(mx, .25f) - gainS) * .2f;
            for (int i = 0; i <= N; ++i) { const float q = std::min(M - 2.f, st - back + span * i / N); const int k = int(q); y[i] = b[k] + (q - k) * (b[std::min(k + 1, M - 1)] - b[k]); }
        }
        save(); scissor(cx - r, cy - r, 2 * r, 2 * r);
        for (int pass = 0; pass < 3; ++pass) {
            beginPath(); bool s = false; const float half = r * .93f; for (int i = 0; i <= N; ++i) { const float x = -half + 2 * half * i / N, l = std::sqrt(std::max(0.f, r * r - x * x)) * .96f, yy = t53::clampf(-y[i] * gainS * r * .72f, -l, l); s ? lineTo(cx + x, cy + yy) : moveTo(cx + x, cy + yy); s = true; }
            lineJoin(ROUND); strokeColor(pass == 0 ? Color(90, 210, 130, .10f) : pass == 1 ? Color(120, 230, 155, .28f) : Color(214, 255, 226, .92f)); strokeWidth(pass == 0 ? 11.f : pass == 1 ? 5.f : 1.7f); stroke();
        }
        resetScissor(); restore();
        beginPath(); ellipse(cx, cy, r + 2, r + 2); fillPaint(radialGradient(cx, cy, r * .72f, r + 2, Color(0, 0, 0, 0.f), Color(0, 0, 0, .62f))); fill();
        beginPath(); ellipse(cx - r * .28f, cy - r * .46f, r * .46f, r * .25f); fillPaint(radialGradient(cx - r * .28f, cy - r * .50f, 2, r * .44f, Color(255, 255, 255, .13f), Color(255, 255, 255, 0.f))); fill();
    }

    void drawPreset() {
        inner(kPreset); std::string s = presetName; text(bold, 16, kPreset.x + 12, kPreset.y + 14.5f, s.c_str(), kInk, ALIGN_LEFT | ALIGN_MIDDLE);
        tri(kPreset.x + kPreset.w - 15, kPreset.y + 15, 5, 1, kInk); tri(kPrev.x + 13, kPrev.y + 14, 5, 2, kSilk); tri(kNext.x + 13, kNext.y + 14, 5, 0, kSilk);
        text(bold, 13, kSave.x + kSave.w / 2, kSave.y + 14, "Save", kSilk);
    }
    void tri(float x, float y, float s, int dir, Color c) { const float a = dir * 1.5707963f; beginPath(); for (int i = 0; i < 3; ++i) { const float t = a + i * 2.0943951f; i ? lineTo(x + std::cos(t) * s, y + std::sin(t) * s) : moveTo(x + std::cos(t) * s, y + std::sin(t) * s); } closePath(); fillColor(c); fill(); }

    float toFrac(uint32_t i, float x) const { const auto& f = kInfo[i]; return f.log ? std::log(x / f.min) / std::log(f.max / f.min) : (x - f.min) / (f.max - f.min); }
    float fromFrac(uint32_t i, float t) const { const auto& f = kInfo[i]; t = t53::clampf(t, 0, 1); const float x = f.log ? f.min * std::pow(f.max / f.min, t) : f.min + t * (f.max - f.min); return f.isInt ? std::floor(x + .5f) : x; }
    std::string valueText(uint32_t i) const {
        char b[32]; const float x = v[i];
        switch (kInfo[i].unit) {
        case uNote: { const int n = int(x + .5f); std::snprintf(b, 32, "%s%d", kKeyNames[n % 12], n / 12 - 1); break; }
        case uOct: std::snprintf(b, 32, "%d oct", int(x + .5f)); break;
        case uMs: if (i == kDelTime && v[kDelaySync] > .5f) return kDivNames[t53::Engine::divIndex(x)]; std::snprintf(b, 32, x < 1000 ? "%.0f ms" : "%.2f s", x < 1000 ? x : x / 1000); break;
        case uHz: std::snprintf(b, 32, "%.1f Hz", x); break; case uCents: std::snprintf(b, 32, "%.0f ct", x); break;
        case uCutoff: std::snprintf(b, 32, x < 1000 ? "%.0f Hz" : "%.1f kHz", x < 1000 ? x : x / 1000); break;
        case uDb: std::snprintf(b, 32, "%+.1f dB", x); break; case uSec: std::snprintf(b, 32, "%.1f s", x); break;
        default: std::snprintf(b, 32, "%.0f %%", x * 100); }
        return b;
    }
    void drawKnob(const KnobPos& k) {
        const float t = toFrac(k.id, v[k.id]); const int f = int(t53::clampf(t, 0, 1) * (kFrames - 1) + .5f); const float S = kSprite;
        for (int i = 0; i <= 10; ++i) { const float a = (kSweep0 + kSweep * i / 10 - 90) * t53::kPi / 180, r0 = kKnobR + 3.2f, r1 = r0 + (i % 5 ? 3.f : 5.f); beginPath(); moveTo(k.x + std::cos(a) * r0, k.y + std::sin(a) * r0); lineTo(k.x + std::cos(a) * r1, k.y + std::sin(a) * r1); strokeColor(Color(228, 217, 190, i % 5 ? .5f : .9f)); strokeWidth(1.1f); stroke(); }
        beginPath(); ellipse(k.x + 3, k.y + 6, kKnobR + 7, kKnobR + 7); fillPaint(radialGradient(k.x + 3, k.y + 6, kKnobR - 5, kKnobR + 6, Color(0, 0, 0, .62f), Color(0, 0, 0, 0.f))); fill();
        beginPath(); rect(k.x - S / 2, k.y - S / 2, S, S); fillPaint(imagePattern(k.x - S / 2 - (f % kGrid) * S, k.y - S / 2 - (f / kGrid) * S, S * kGrid, S * kGrid, 0, knobs, 1)); fill();
        const bool show = drag == int(k.id) || hover == int(k.id);
        const bool off = (k.id == kCutoff || k.id == kReso) ? v[kFilterOn] < .5f : k.id >= kDelTime && k.id <= kDelMix ? v[kDelayOn] < .5f : k.id >= kRevSize && k.id <= kRevMix ? v[kReverbOn] < .5f : false;
        text(show ? bold : font, 14, k.x, k.y + 36, show ? valueText(k.id).c_str() : kInfo[k.id].label, off ? kDim : kSilk);
    }

    // ---------------------------------------------------------------- lists, naming, hints
    static constexpr float kRow = 24, kCol = 184, kBlock = 30 + 4 * kRow + 8;
    static int inGroup(int g, int q) { for (int i = 0; i < int(kNumPresets); ++i) if (kPresets[i].group == g && q-- == 0) return i; return -1; }
    Rect popRect() const {
        if (popup == pPreset) return { (kW - 4 * kCol - 20) / 2, kPreset.y + kPreset.h + 8, 4 * kCol + 20, 2 * kBlock + 40 };
        if (popup == pKey) return { kKeyWin.x, kKeyWin.y - 12 * 21 - 14, 66, 12 * 21 + 8 };
        if (popup == pScale) return { kScaleWin.x, kScaleWin.y - kNumScales * 21 - 14, 104, kNumScales * 21 + 8 };
        return { kPreset.x - 20, kPreset.y + 40, 330, 112 };
    }
    int popHit(float x, float y) const { // preset number, 100+n for own ones, or list row
        const Rect r = popRect(); if (!r.has(x, y)) return -1;
        if (popup == pPreset) {
            const int c = int((x - r.x - 10) / kCol), b = int((y - r.y - 6) / kBlock), q = int((y - r.y - 6 - b * kBlock - 30) / kRow);
            if (c < 0 || c > 3 || b > 1 || y - r.y - 6 - b * kBlock < 30 || q > 3) return -1;
            if (b * 4 + c < kNumGroups) return inGroup(b * 4 + c, q);
            return q + ownTop < int(user.size()) ? 100 + q + ownTop : -1;
        }
        const int q = int((y - r.y - 4) / 21); return q >= 0 && q < (popup == pKey ? 12 : kNumScales) ? q : -1;
    }
    void drawPopup() {
        if (popup == pNone) return; const Rect r = popRect(); const int h = popHit(mx, my);
        beginPath(); rect(r.x - 14, r.y - 10, r.w + 34, r.h + 40); fillPaint(boxGradient(r.x + 3, r.y + 7, r.w, r.h, 8, 18, Color(0, 0, 0, .6f), Color(0, 0, 0, 0.f))); fill();
        beginPath(); roundedRect(r.x, r.y, r.w, r.h, 5); fillColor(kPaper); fill(); beginPath(); roundedRect(r.x + 3.5f, r.y + 3.5f, r.w - 7, r.h - 7, 3); strokeColor(Color(43, 34, 27, .5f)); strokeWidth(1); stroke();
        auto row = [&](float x, float y, float w, float rh, const char* t, bool sel, bool hov) { if (sel || hov) { beginPath(); roundedRect(x, y, w, rh - 2, 3); fillColor(sel ? kInk : Color(43, 34, 27, .13f)); fill(); } text(sel ? bold : font, rh > 22 ? 14.5f : 13, x + 8, y + rh / 2 - 1, t, sel ? kPaper : kInk, ALIGN_LEFT | ALIGN_MIDDLE); };
        if (popup == pPreset) {
            int cur = -1;
            for (int g = 0; g <= kNumGroups; ++g) {
                const bool own = g == kNumGroups; const float x = r.x + 10 + (g % 4) * kCol, y = r.y + 6 + (g / 4) * kBlock;
                text(bold, 14, x + 8, y + 17, own ? (german ? "Eigene" : "My sounds") : kGroupNames[german][g], kRed, ALIGN_LEFT | ALIGN_MIDDLE);
                for (int q = 0; q < 4; ++q) {
                    const int i = own ? (q + ownTop < int(user.size()) ? 100 + q + ownTop : -1) : inGroup(g, q); if (i < 0) break;
                    const char* n = own ? user[i - 100].name.c_str() : kPresets[i].name; const bool sel = presetName == n; if (sel && !own) cur = i;
                    row(x, y + 30 + q * kRow, kCol - 8, kRow, n, sel, h == i);
                }
                if (own && user.empty()) text(font, 13, x + 8, y + 41, german ? "Mit Save anlegen" : "Create with Save", Color(43, 34, 27, .65f), ALIGN_LEFT | ALIGN_MIDDLE);
                if (own && int(user.size()) > 4) { tri(x + kCol - 24, y + 17, 4, 1, kInk); tri(x + kCol - 36, y + 17, 4, 3, kInk); }
            }
            const float by = r.y + r.h - 34; beginPath(); moveTo(r.x + 16, by); lineTo(r.x + r.w - 16, by); strokeColor(Color(43, 34, 27, .35f)); strokeWidth(1); stroke();
            const int d = h >= 0 && h < 100 ? h : h < 0 ? cur : -1; if (d >= 0) text(font, 14, r.x + 18, by + 16, (std::string(kPresets[d].name) + ": " + (german ? kPresets[d].de : kPresets[d].en)).c_str(), kInk, ALIGN_LEFT | ALIGN_MIDDLE);
        } else if (popup == pSave) {
            text(bold, 15, r.x + 16, r.y + 24, german ? "Klang speichern unter" : "Save sound as", kInk, ALIGN_LEFT | ALIGN_MIDDLE);
            beginPath(); rect(r.x + 16, r.y + 40, r.w - 32, 26); fillColor(Color(255, 250, 236, .75f)); fill(); strokeColor(kInk); strokeWidth(1); stroke();
            text(font, 15, r.x + 24, r.y + 53.5f, (saveName + "|").c_str(), kInk, ALIGN_LEFT | ALIGN_MIDDLE);
            text(font, 12.5f, r.x + 16, r.y + 88, german ? "Eingabetaste speichert, Esc bricht ab" : "Enter saves, Esc cancels", Color(43, 34, 27, .8f), ALIGN_LEFT | ALIGN_MIDDLE);
        } else { const int n = popup == pKey ? 12 : kNumScales, cur = int(v[popup == pKey ? kKey : kScale] + .5f); for (int q = 0; q < n; ++q) row(r.x + 5, r.y + 5 + q * 21, r.w - 10, 21, popup == pKey ? kKeyNames[q] : kScaleNames[q], q == cur, q == h); }
    }
    void drawTip() {
        if (!tipOn || tipId < 0 || popup != pNone || drag >= 0) return; const T53Tip& t = tipId == 1000 ? kChartTip : kTips[tipId]; const char* s = german ? t.de : t.en; if (!*s) return;
        float x = 0, y = 0; if (tipId == 1000) { x = kField.x + kField.w / 2; y = kField.y + kField.h + 26; } else { for (auto& k : kKnobs) if (int(k.id) == tipId) { x = k.x; y = k.y + 60; } for (auto& k : kToggles) if (int(k.id) == tipId) { x = k.x; y = k.y + 30; } if (tipId == kKey || tipId == kScale) { x = kScaleWin.x + 33; y = kScaleWin.y + 42; } }
        const float w = textW(font, 13.5f, s) + 22; x = t53::clampf(x - w / 2, 10, kW - w - 10); y = std::min(y, kH - 18.f);
        beginPath(); rect(x - 8, y - 16, w + 20, 42); fillPaint(boxGradient(x + 2, y - 9, w, 25, 4, 10, Color(0, 0, 0, .55f), Color(0, 0, 0, 0.f))); fill();
        beginPath(); roundedRect(x, y - 13, w, 26, 3); fillColor(kPaper); fill(); text(font, 13.5f, x + 11, y, s, kInk, ALIGN_LEFT | ALIGN_MIDDLE);
    }

    // ---------------------------------------------------------------- input
    static constexpr int kHandDrag = 2000;
    Theremin53Plugin* plugin() { return static_cast<Theremin53Plugin*>(getPluginInstancePointer()); }
    void local(const DGL_NAMESPACE::Point<double>& p) { mx = float((p.getX() - ox) / sc); my = float((p.getY() - oy) / sc); }
    void put(uint32_t i, float x) { v[i] = x; setParameterValue(i, x); repaint(); }
    void click(uint32_t i, float x) { editParameter(i, true); put(i, x); editParameter(i, false); }
    void hand() { put(kPitch, t53::clampf((mx - kField.x) / kField.w, 0, 1)); put(kVolume, t53::clampf((kField.y + kField.h - 14 - my) / (kField.h - 42), 0.02f, 1)); }
    void load(const char* name, const float* x) { for (uint32_t k = 2; k < kParamInCount; ++k) click(k, x[k - 2]); presetName = name; setState("preset", name); repaint(); }
    void step(int d) { const int n = int(kNumPresets + user.size()); int c = 0; for (int i = 0; i < n; ++i) if (presetName == nameAt(i)) c = i; pickPreset((c + d + n) % n); }
    const char* nameAt(int i) const { return i < int(kNumPresets) ? kPresets[i].name : user[i - kNumPresets].name.c_str(); }
    void pickPreset(int i) { if (i < int(kNumPresets)) load(kPresets[i].name, kPresets[i].v); else { const auto u = user[i - kNumPresets]; load(u.name.c_str(), u.v); } }
    int knobAt() const { for (auto& k : kKnobs) if (std::hypot(mx - k.x, my - k.y) < kKnobR + 6) return int(k.id); return -1; }
    int toggleAt() const { for (auto& t : kToggles) if (std::fabs(mx - t.x) < 15 && std::fabs(my - t.y) < 15) return int(t.id); return -1; }

    bool onMouse(const MouseEvent& e) override {
        local(e.pos); if (e.button != 1) return false;
        if (!e.press) {
            if (drag == kHandDrag) { if (!(e.mod & kModifierShift)) put(kVolume, 0); editParameter(kPitch, false); editParameter(kVolume, false); } else if (drag >= 0) editParameter(uint32_t(drag), false);
            drag = -1; repaint(); return true;
        }
        tipOn = false; tipId = -1; if (auto* p = plugin()) p->used();
        if (popup != pNone) {
            const int h = popup == pSave ? -1 : popHit(mx, my); const Popup was = popup; if (was == pSave && popRect().has(mx, my)) return true; popup = pNone;
            if (h >= 0) { if (was == pPreset) pickPreset(h >= 100 ? int(kNumPresets) + h - 100 : h); else click(was == pKey ? kKey : kScale, float(h)); } repaint(); return true;
        }
        if (kField.has(mx, my)) { drag = kHandDrag; editParameter(kPitch, true); editParameter(kVolume, true); trail.clear(); hand(); return true; }
        if (kPreset.has(mx, my)) popup = pPreset; else if (kPrev.has(mx, my)) step(-1); else if (kNext.has(mx, my)) step(1);
        else if (kSave.has(mx, my)) { popup = pSave; saveName.clear(); } else if (kKeyWin.has(mx, my)) popup = pKey; else if (kScaleWin.has(mx, my)) popup = pScale;
        else if (kHelp.has(mx, my)) { tipId = 1000; tipOn = true; }
        const int t = toggleAt(); if (t >= 0) { click(uint32_t(t), v[t] > .5f ? 0.f : 1.f); return true; }
        const int k = knobAt(); if (k >= 0) {
            const auto now = Clock::now(); if (lastKnob == k && std::chrono::duration<float>(now - lastClick).count() < .32f) { click(uint32_t(k), kInfo[k].def); lastKnob = -1; return true; }
            lastKnob = k; lastClick = now; drag = k; dragFrac = toFrac(uint32_t(k), v[k]); dragY = my; editParameter(uint32_t(k), true);
        }
        repaint(); return true;
    }
    bool onMotion(const MotionEvent& e) override {
        local(e.pos);
        if (drag == kHandDrag) { hand(); return true; }
        if (drag >= 0) { dragFrac = t53::clampf(dragFrac + (dragY - my) / ((e.mod & kModifierShift) ? 1400.f : 190.f), 0, 1); dragY = my; put(uint32_t(drag), fromFrac(uint32_t(drag), dragFrac)); return true; }
        const int h = popup == pNone ? knobAt() : -1; int t = h; if (popup == pNone && t < 0) { t = toggleAt(); if (t < 0 && kKeyWin.has(mx, my)) t = kKey; if (t < 0 && kScaleWin.has(mx, my)) t = kScale; }
        if (t != tipId) { tipId = t; tipOn = false; tipSince = Clock::now(); }
        if (h != hover || popup != pNone || tipOn) repaint(); hover = h; return true;
    }
    bool onScroll(const ScrollEvent& e) override {
        local(e.pos); const float d = float(e.delta.getY()); if (d == 0) return false;
        if (popup == pPreset) { ownTop = std::max(0, std::min(int(user.size()) - 4, ownTop + (d > 0 ? -1 : 1))); repaint(); return true; } if (popup != pNone) return true;
        int k = knobAt();
        if (k < 0) { k = kKeyWin.has(mx, my) ? int(kKey) : kScaleWin.has(mx, my) ? int(kScale) : -1; if (k < 0) return false; }
        const auto& f = kInfo[k]; click(uint32_t(k), f.isInt ? t53::clampf(v[k] + (d > 0 ? 1 : -1), f.min, f.max) : fromFrac(uint32_t(k), toFrac(uint32_t(k), v[k]) + d * ((e.mod & kModifierShift) ? .004f : .025f))); return true;
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if (popup == pNone || !e.press) return popup != pNone;
        if (e.key == kKeyEscape) popup = pNone;
        else if (popup == pSave && e.key == kKeyBackspace) { while (!saveName.empty() && (saveName.back() & 0xC0) == 0x80) saveName.pop_back(); if (!saveName.empty()) saveName.pop_back(); }
        else if (popup == pSave && e.key == kKeyEnter) { if (t53user::save(saveName, v + 2)) { user = t53user::loadAll(); presetName = t53user::clean(saveName); setState("preset", presetName.c_str()); } popup = pNone; }
        repaint(); return true;
    }
    bool onCharacterInput(const CharacterInputEvent& e) override { if (popup != pSave) return false; if (static_cast<uint8_t>(e.string[0]) >= 32 && e.string[0] != 127 && saveName.size() < 28) { saveName += e.string; repaint(); } return true; }

private:
    float v[kParamInCount]; float note = 60, level = 0, glow = 0, gainS = 1; bool on = false, wasOn = false, german = false, tipOn = false;
    FontId font = -1, bold = -1; NanoImage case_, hot, knobs, toggles; float sc = 1, ox = 0, oy = 0, mx = -1, my = -1, dragY = 0, dragFrac = 0;
    uint32_t remoteSeen = 0; int ownTop = 0, drag = -1, hover = -1, lastKnob = -1, tipId = -1; Popup popup = pNone; std::string presetName = kPresets[0].name, saveName; std::deque<Pt> trail;
    std::vector<t53user::Sound> user; Clock::time_point last = Clock::now(), lastClick, tipSince;
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Theremin53UI)
};
UI* createUI() { return new Theremin53UI(); }
END_NAMESPACE_DISTRHO
