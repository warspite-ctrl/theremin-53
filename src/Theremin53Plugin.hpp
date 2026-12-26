// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - connects the engine to the host
#pragma once
#include "DistrhoPlugin.hpp"
#include "Presets.hpp"
#include "ThereminDSP.hpp"
START_NAMESPACE_DISTRHO
class Theremin53Plugin : public Plugin {
public:
    Theremin53Plugin() : Plugin(kParamCount, kNumPresets, 1) { loadProgram(0); eng.prepare(getSampleRate()); }
    t53::Engine eng;
protected:
    const char* getLabel() const override { return "Theremin53"; }
    const char* getDescription() const override { return "Theremin for MIDI, automation and mouse."; }
    const char* getMaker() const override { return DISTRHO_PLUGIN_BRAND; }
    const char* getLicense() const override { return "GPL-3.0-or-later"; }
    uint32_t getVersion() const override { return d_version(T53_VERSION_MAJOR, T53_VERSION_MINOR, T53_VERSION_PATCH); }
    void initParameter(uint32_t i, Parameter& q) override {
        if (i >= kParamInCount) {
            q.hints = kParameterIsOutput; q.name = i == kOutNote ? "Sounding Note" : "Level"; q.symbol = i == kOutNote ? "out_note" : "out_level";
            q.ranges.min = 0; q.ranges.max = i == kOutNote ? 140.f : 1.f; q.ranges.def = 0; return;
        }
        const T53Info& f = kInfo[i];
        q.hints = kParameterIsAutomatable | (f.unit == uSwitch ? kParameterIsBoolean : f.isInt ? kParameterIsInteger : 0) | (f.log ? kParameterIsLogarithmic : 0);
        q.name = f.name; q.symbol = f.symbol; q.ranges.min = f.min; q.ranges.max = f.max; q.ranges.def = f.def;
        switch (f.unit) { case uMs: q.unit = "ms"; break; case uHz: case uCutoff: q.unit = "Hz"; break; case uCents: q.unit = "ct"; break; case uDb: q.unit = "dB"; break; case uSec: q.unit = "s"; break; case uOct: q.unit = "oct"; break; default: break; }
        auto list = [&q](int n, const char* const* names) { auto* v = new ParameterEnumerationValue[n]; for (int k = 0; k < n; ++k) { v[k].label = names[k]; v[k].value = float(k); } q.enumValues.count = uint8_t(n); q.enumValues.values = v; q.enumValues.restrictedMode = true; };
        if (i == kKey) list(12, kKeyNames); else if (i == kScale) list(kNumScales, kScaleNames);
    }
    void initProgramName(uint32_t i, String& n) override { if (i < kNumPresets) n = kPresets[i].name; }
    void loadProgram(uint32_t i) override { if (i < kNumPresets) { for (uint32_t k = 2; k < kParamInCount; ++k) eng.set(k, kPresets[i].v[k - 2]); preset = kPresets[i].name; } }
    void initState(uint32_t, State& s) override { s.key = "preset"; s.label = "Preset"; s.defaultValue = kPresets[0].name; }
    void setState(const char* k, const char* x) override { if (!std::strcmp(k, "preset")) preset = x; }
    String getState(const char* k) const override { return !std::strcmp(k, "preset") ? preset : String(); }
    float getParameterValue(uint32_t i) const override { return i < kParamInCount ? eng.get(i) : i == kOutNote ? eng.shownNote() : t53::clampf(eng.level(), 0, 1); }
    void setParameterValue(uint32_t i, float v) override { eng.set(i, v); }
    void activate() override { eng.reset(); }
    void sampleRateChanged(double sr) override { eng.prepare(sr); }
    void run(const float**, float** out, uint32_t frames, const MidiEvent* ev, uint32_t n) override {
        const TimePosition& t = getTimePosition(); if (t.bbt.valid) eng.tempo(t.bbt.beatsPerMinute);
        uint32_t at = 0;
        for (uint32_t k = 0; k < n; ++k) {
            const uint32_t f = std::min(ev[k].frame, frames); if (f > at) { eng.process(out[0] + at, out[1] + at, f - at); at = f; }
            if (ev[k].size <= 3) eng.midi(ev[k].data, ev[k].size);
        }
        if (at < frames) eng.process(out[0] + at, out[1] + at, frames - at);
    }
private:
    String preset; // name shown in the window, saved with the project
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Theremin53Plugin)
};
END_NAMESPACE_DISTRHO
