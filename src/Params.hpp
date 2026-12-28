// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - parameter list shared by the engine, the plugin and the window
#pragma once
#include <cstdint>

enum T53Param : uint32_t {
    // the two "hands"
    kPitch = 0, kVolume,
    // hand range and behaviour
    kLowNote, kRange, kGlide, kSnap, kKey, kScale,
    kVibRate, kVibDepth,
    kAttack, kRelease,
    kCutoff, kReso,
    kOutput,
    // tone
    kWave, kVoice, kSub, kDrive,
    // experiments
    kNoise, kDrift, kBeat, kDrone,
    // space
    kDelTime, kDelFb, kDelMix,
    kRevSize, kRevTone, kRevMix,
    // switches
    kFilterOn, kDelayOn, kDelaySync, kReverbOn, kMidiVol,
    kParamInCount,
    // read-only values for the window
    kOutNote = kParamInCount, kOutLevel,
    kParamCount
};

// added to a parameter number in requestParameterValueChange: start and end of a movement (cmake/PatchDpf.cmake)
static constexpr uint32_t kT53EditBegin = 1u << 30, kT53EditEnd = 1u << 29;

enum T53Unit : uint8_t { uPercent, uNote, uOct, uMs, uHz, uCents, uCutoff, uDb, uKey, uScale, uSec, uSwitch };

struct T53Info {
    const char* name;    // shown in the DAW's automation list
    const char* symbol;
    const char* label;   // engraved on the panel
    float min, max, def;
    T53Unit unit;
    bool isInt;
    bool log;            // knob travel is logarithmic
};

static constexpr T53Info kInfo[kParamInCount] = {
    { "Pitch",           "pitch",      "Pitch",     0.f, 1.f,   0.5f, uPercent, false, false },
    { "Volume",          "volume",     "Volume",    0.f, 1.f,   0.f,  uPercent, false, false },
    { "Low Note",        "low_note",   "Low note",  24.f, 72.f, 48.f, uNote,    true,  false },
    { "Range",           "range",      "Range",     1.f, 6.f,   3.f,  uOct,     true,  false },
    { "Glide",           "glide",      "Glide",     5.f, 2000.f, 120.f, uMs,    false, true  },
    { "Pitch Snap",      "snap",       "Snap",      0.f, 1.f,   0.f,  uPercent, false, false },
    { "Key",             "key",        "Key",       0.f, 11.f,  0.f,  uKey,     true,  false },
    { "Scale",           "scale",      "Scale",     0.f, 7.f,   0.f,  uScale,   true,  false },
    { "Vibrato Rate",    "vib_rate",   "Rate",      0.5f, 12.f, 5.6f, uHz,      false, false },
    { "Vibrato Depth",   "vib_depth",  "Depth",     0.f, 200.f, 32.f, uCents,   false, false },
    { "Attack",          "attack",     "Attack",    2.f, 3000.f, 70.f, uMs,     false, true  },
    { "Release",         "release",    "Release",   10.f, 6000.f, 220.f, uMs,   false, true  },
    { "Filter Cutoff",   "cutoff",     "Cutoff",    60.f, 18000.f, 6500.f, uCutoff, false, true },
    { "Filter Resonance","resonance",  "Peak",      0.f, 1.f,   0.1f, uPercent, false, false },
    { "Output",          "output",     "Output",    -36.f, 12.f, 0.f, uDb,      false, false },
    { "Wave",            "wave",       "Wave",      0.f, 1.f,   0.33f, uPercent, false, false },
    { "Voice",           "voice",      "Voice",     0.f, 1.f,   0.4f, uPercent, false, false },
    { "Sub Octave",      "sub",        "Sub",       0.f, 1.f,   0.f,  uPercent, false, false },
    { "Drive",           "drive",      "Drive",     0.f, 1.f,   0.08f, uPercent, false, false },
    { "Noise",           "noise",      "Noise",     0.f, 1.f,   0.03f, uPercent, false, false },
    { "Drift",           "drift",      "Drift",     0.f, 1.f,   0.08f, uPercent, false, false },
    { "Beat",            "beat",       "Beat",      0.f, 1.f,   0.f,  uPercent, false, false },
    { "Drone",           "drone",      "Drone",     0.f, 1.f,   0.f,  uPercent, false, false },
    { "Delay Time",      "del_time",   "Time",      30.f, 1500.f, 380.f, uMs,   false, true  },
    { "Delay Repeats",   "del_fb",     "Repeats",   0.f, 1.f,   0.35f, uPercent, false, false },
    { "Delay Mix",       "del_mix",    "Mix",       0.f, 1.f,   0.18f, uPercent, false, false },
    { "Reverb Size",     "rev_size",   "Size",      0.5f, 14.f, 2.6f, uSec,     false, true  },
    { "Reverb Tone",     "rev_tone",   "Tone",      0.f, 1.f,   0.5f, uPercent, false, false },
    { "Reverb Mix",      "rev_mix",    "Mix",       0.f, 1.f,   0.28f, uPercent, false, false },
    { "Filter On",       "filter_on",  "Filter",    0.f, 1.f,   1.f,  uSwitch,  true,  false },
    { "Delay On",        "delay_on",   "Delay",     0.f, 1.f,   1.f,  uSwitch,  true,  false },
    { "Delay Sync",      "delay_sync", "Sync",      0.f, 1.f,   0.f,  uSwitch,  true,  false },
    { "Reverb On",       "reverb_on",  "Reverb",    0.f, 1.f,   1.f,  uSwitch,  true,  false },
    // 0: how hard a key is struck sets the loudness, 1: the Volume hand / automation does
    { "MIDI Volume from Hand", "midi_vol", "Hand volume", 0.f, 1.f, 0.f, uSwitch, true, false },
};

static constexpr const char* kKeyNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
static constexpr int kNumScales = 8;
static constexpr const char* kScaleNames[kNumScales] = {
    "Chromatic", "Major", "Minor", "Harm. minor", "Phrygian", "Pentatonic", "Whole tone", "Misirlou" }; // the last one is the double harmonic scale
static constexpr uint16_t kScaleMask[kNumScales] = { // bit n = semitone n above the key
    0xFFF, 0xAB5, 0x5AD, 0x9AD, 0x5AB, 0x4A9, 0x555, 0x9B3 };

// note lengths offered by the Time knob while Sync is on (in quarter notes)
static constexpr int kNumDiv = 10;
static constexpr float kDivBeats[kNumDiv] = { 0.25f, 1.f/3.f, 0.5f, 2.f/3.f, 0.75f, 1.f, 1.5f, 2.f, 3.f, 4.f };
static constexpr const char* kDivNames[kNumDiv] = { "1/16","1/8 T","1/8","1/4 T","1/8 dot","1/4","1/4 dot","1/2","1/2 dot","1/1" };
