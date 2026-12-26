// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - language of the user's system
// (own file, because the system headers clash with names used in the window code)
#include "SystemLanguage.hpp"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
bool t53SystemIsGerman() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN; }
#elif defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
bool t53SystemIsGerman() {
    const CFArrayRef a = CFLocaleCopyPreferredLanguages(); if (!a) return false;
    const bool de = CFArrayGetCount(a) > 0 && CFStringHasPrefix(static_cast<CFStringRef>(CFArrayGetValueAtIndex(a, 0)), CFSTR("de")); CFRelease(a); return de;
}
#else
#include <cstdlib>
bool t53SystemIsGerman() { const char* l = std::getenv("LANG"); return l && l[0] == 'd' && l[1] == 'e'; }
#endif
