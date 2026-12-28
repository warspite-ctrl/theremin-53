// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - the picture for the display of a Kontrol S-Series MK3: the rendered case (KontrolAssets.hpp) plus preset name, note
// scale and scope. Everything is drawn in software, so it needs neither a window nor a graphics card.
#pragma once
#include <string>
namespace t53kontrol {
struct Look {
    std::string name; int low = 48, octaves = 3; float wave = .33f, voice = .4f, drive = .08f;
    bool operator==(const Look& o) const { return name == o.name && low == o.low && octaves == o.octaves && wave == o.wave && voice == o.voice && drive == o.drive; }
};
std::string picture(const Look& look); // PNG file, 1280 x 212
}
