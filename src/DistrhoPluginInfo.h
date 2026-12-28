// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
#pragma once
#define DISTRHO_PLUGIN_BRAND   "Vintage63"
#define DISTRHO_PLUGIN_NAME    "Theremin 53"
#define DISTRHO_PLUGIN_URI     "https://vintage63.audio/plugins/theremin-53"
#define DISTRHO_PLUGIN_CLAP_ID "audio.vintage63.theremin53"
#define DISTRHO_PLUGIN_BRAND_ID  Vt63
#define DISTRHO_PLUGIN_UNIQUE_ID Tm53
#define DISTRHO_PLUGIN_HAS_UI 1
#define DISTRHO_PLUGIN_IS_RT_SAFE 1
#define DISTRHO_PLUGIN_IS_SYNTH 1
#define DISTRHO_PLUGIN_NUM_INPUTS 0
#define DISTRHO_PLUGIN_NUM_OUTPUTS 2
#define DISTRHO_PLUGIN_WANT_MIDI_INPUT 1
#define DISTRHO_PLUGIN_WANT_TIMEPOS 1
#define DISTRHO_PLUGIN_WANT_PROGRAMS 1
#define DISTRHO_PLUGIN_WANT_STATE 1
#define DISTRHO_PLUGIN_WANT_FULL_STATE 1
#define DISTRHO_PLUGIN_WANT_DIRECT_ACCESS 1
#ifdef _WIN32 // the keyboard control (KontrolMk3.hpp) moves parameters like a hand in the window does
#define DISTRHO_PLUGIN_WANT_PARAMETER_VALUE_CHANGE_REQUEST 1
#endif
#define DISTRHO_UI_DEFAULT_WIDTH 1100
#define DISTRHO_UI_DEFAULT_HEIGHT 720
#define DISTRHO_UI_USER_RESIZABLE 1
#define DISTRHO_UI_USE_NANOVG 1
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Instrument|Synth"
// raise this for every new release: the build on GitHub publishes a release when it sees a new number
#define T53_VERSION_MAJOR 1
#define T53_VERSION_MINOR 1
#define T53_VERSION_PATCH 2
