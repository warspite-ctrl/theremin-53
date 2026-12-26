// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - own sounds, one small text file each, in the user's application data folder
#pragma once
#include "Params.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <locale>
#include <sstream>
#include <string>
#include <vector>
namespace t53user {
namespace fs = std::filesystem;
struct Sound { std::string name; float v[kParamInCount - 2]; };
inline fs::path dir() {
#ifdef _WIN32
    const wchar_t* b = _wgetenv(L"APPDATA"); fs::path p = b ? fs::path(b) : fs::path(L".");
#elif defined(__APPLE__)
    const char* h = std::getenv("HOME"); fs::path p = (h ? fs::path(h) : fs::path(".")) / "Library" / "Application Support";
#else
    const char* h = std::getenv("HOME"); fs::path p = (h ? fs::path(h) : fs::path(".")) / ".config";
#endif
    return p / "Vintage63" / "Theremin 53" / "Sounds";
}
inline std::string clean(std::string s) { s.erase(std::remove_if(s.begin(), s.end(), [](char c) { return static_cast<unsigned char>(c) < 32 || std::string("<>:\"/\\|?*").find(c) != std::string::npos; }), s.end()); while (!s.empty() && (s.back() == ' ' || s.back() == '.')) s.pop_back(); while (!s.empty() && s.front() == ' ') s.erase(s.begin()); return s; }
inline bool save(const std::string& name, const float* v) {
    const std::string n = clean(name); if (n.empty()) return false; std::error_code ec; fs::create_directories(dir(), ec);
    std::ofstream o(dir() / fs::u8path(n + ".sound")); if (!o) return false; o.imbue(std::locale::classic());
    for (uint32_t i = 2; i < kParamInCount; ++i) o << kInfo[i].symbol << "=" << v[i - 2] << "\n"; return bool(o);
}
inline std::vector<Sound> loadAll() {
    std::vector<Sound> r; std::error_code ec; fs::directory_iterator it(dir(), ec), end;
    for (; !ec && it != end; it.increment(ec)) { if (it->path().extension() != ".sound") continue; Sound s; s.name = it->path().stem().u8string(); for (uint32_t i = 2; i < kParamInCount; ++i) s.v[i - 2] = kInfo[i].def;
        std::ifstream in(it->path()); std::string l; while (std::getline(in, l)) { const auto e = l.find('='); if (e == std::string::npos) continue; std::istringstream x(l.substr(e + 1)); x.imbue(std::locale::classic()); float f; if (!(x >> f)) continue; for (uint32_t i = 2; i < kParamInCount; ++i) if (l.compare(0, e, kInfo[i].symbol) == 0) s.v[i - 2] = std::min(kInfo[i].max, std::max(kInfo[i].min, f)); }
        r.push_back(s); }
    std::sort(r.begin(), r.end(), [](const Sound& a, const Sound& b) { return a.name < b.name; }); return r;
}
}
