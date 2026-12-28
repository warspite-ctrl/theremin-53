// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - display, knobs, 4D encoder and key lights of a Native Instruments Kontrol S-Series MK3 (Windows only).
// All instances of the plugin in one program share one connection; it follows the instance used last. Without such a
// keyboard nothing happens. It uses the service that Native Instruments installs with the keyboard, over an interface that
// is not officially documented: an update by NI may break this part, never the sound.
// An empty file "no-keyboard.txt" in %APPDATA%\Vintage63\Theremin 53 switches it off; if a file "keyboard.log" exists
// there, what happens is written into it.
#pragma once
#include <cstdint>
#include <memory>
namespace t53kontrol {
// what the plugin does for the keyboard; edit... and load are only called on the thread that called activated()
struct Target {
    virtual ~Target() = default;
    virtual float value(uint32_t param) const = 0;
    virtual void editBegin(uint32_t param) = 0;
    virtual void edit(uint32_t param, float value) = 0;
    virtual void editEnd(uint32_t param) = 0;
    virtual void loadSound(const char* name, const float* values) = 0; // values of the parameters from kLowNote on
};
#ifdef _WIN32
class Client {
public:
    explicit Client(Target& t);
    ~Client();
    void activated();                     // by the host's main thread, before audio runs
    void soundName(const char* name);     // the name shown in the plugin window has changed
    void used() noexcept;                 // the user works in this instance's window
    void audio(bool notes, bool playing) noexcept; // from the audio thread, once per block
    struct Impl;
private:
    std::shared_ptr<Impl> d;
};
#else
class Client {
public:
    explicit Client(Target&) {}
    void activated() {} void soundName(const char*) {} void used() noexcept {} void audio(bool, bool) noexcept {}
};
#endif
}
