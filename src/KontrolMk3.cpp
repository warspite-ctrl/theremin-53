// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
#ifdef _WIN32
#include "KontrolWire.hpp"
#include "KontrolMk3.hpp"
#include "KontrolPicture.hpp"
#include "Presets.hpp"
#include "UserPresets.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <fstream>
#include <thread>
namespace t53kontrol {
namespace {
using Millis = int64_t;
Millis now() { return Millis(GetTickCount64()); }
constexpr uint32_t kNumFactory = sizeof kPresets / sizeof kPresets[0], kSound = kParamInCount, kCount = kParamInCount + 1; // kSound: the knob that chooses the preset
constexpr uint32_t kFirst = kLowNote, kValues = kParamInCount - kFirst;
constexpr Millis kHold = 400;             // a knob belongs to the hand on it for this long before the plugin's value counts again

struct Page { const char* name; int id[8]; };
constexpr Page kPages[] = {
    { "Play", { int(kSound), kCutoff, kReso, kVibRate, kVibDepth, kAttack, kRelease, kOutput } },
    { "Tone", { kWave, kVoice, kSub, kDrive, kNoise, kDrift, kBeat, kDrone } },
    { "Echo and reverb", { kDelTime, kDelFb, kDelMix, kDelayOn, kRevSize, kRevTone, kRevMix, kReverbOn } },
    { "Hands", { kPitch, kVolume, kMidiVol, kLowNote, kRange, kSnap, kKey, kScale } },
    { "More", { kGlide, kFilterOn, kDelaySync, -1, -1, -1, -1, -1 } } };
// what fits under a knob; the display cuts longer names into abbreviations
constexpr const char* kShort[] = { "Concert", "Mus.Saw", "Radio", "Surf", "Saucer", "Martian", "Ray Gun", "Station", "Soprano", "Baritone", "Pad", "Bowl", "Wind",
    "Manor", "Noir", "Knife", "Spooky", "Siren", "Chain", "Swamp", "Choir", "Waves", "Lab", "Trafo", "DeepSea" };
static_assert(sizeof kShort / sizeof kShort[0] == kNumFactory, "one short name for every preset");
const char* label(uint32_t i) { switch (i) { case kSound: return "Preset"; case kVibRate: return "Vib. rate"; case kVibDepth: return "Vib. depth"; case kDelMix: return "Delay mix"; case kRevMix: return "Reverb mix"; case kMidiVol: return "MIDI volume"; default: return kInfo[i].label; } }
std::filesystem::path folder() { return t53user::dir().parent_path(); }
void note(const std::string& s) { // support log, only when the user has created the file
    std::error_code ec; const auto p = folder() / "keyboard.log"; const auto n = std::filesystem::file_size(p, ec); if (ec || n > 2000000) return;
    std::ofstream o(p, std::ios::app); const std::time_t t = std::time(nullptr); char b[16]; std::strftime(b, sizeof b, "%H:%M:%S ", std::localtime(&t)); o << b << s << "\n";
}
}

// ---------------------------------------------------------------- one plugin instance
struct Job { enum Kind { Begin, Set, End, Load } kind; uint32_t id; float v; std::string name; std::array<float, kValues> all; };
struct Client::Impl {
    explicit Impl(Target& t) : target(&t) {}
    Target* target; HWND window = nullptr;                   // both only used on the host's main thread, except for PostMessage
    std::atomic<bool> ran { false }; std::atomic<Millis> played { 0 }, worked { 0 };
    std::mutex m; std::deque<Job> jobs; std::string sound;   // guarded by m; target may be read while m is held
    void post(Job j) {
        std::lock_guard<std::mutex> l(m); if (!window) return;
        if (!jobs.empty() && jobs.back().kind == j.kind && jobs.back().id == j.id && (j.kind == Job::Set || j.kind == Job::Load)) jobs.back() = std::move(j); else if (jobs.size() < 5000) jobs.push_back(std::move(j));
        PostMessageW(window, WM_APP, 0, 0);
    }
    void drain() { // host's main thread
        for (;;) {
            Job j; { std::lock_guard<std::mutex> l(m); if (jobs.empty()) return; j = std::move(jobs.front()); jobs.pop_front(); }
            switch (j.kind) { case Job::Begin: target->editBegin(j.id); break; case Job::Set: target->edit(j.id, j.v); break; case Job::End: target->editEnd(j.id); break; case Job::Load: target->loadSound(j.name.c_str(), j.all.data()); break; }
        }
    }
    static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM a, LPARAM b) { if (msg == WM_APP) { if (auto* d = reinterpret_cast<Impl*>(GetWindowLongPtrW(w, GWLP_USERDATA))) d->drain(); return 0; } return DefWindowProcW(w, msg, a, b); }
    void openWindow() { // receives the jobs on the main thread; also works while the plugin window is closed
        static const wchar_t* const cls = L"Theremin53Kontrol"; HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&Impl::proc), &self);
        WNDCLASSW c {}; c.lpfnWndProc = &Impl::proc; c.hInstance = self; c.lpszClassName = cls; RegisterClassW(&c);
        const HWND w = CreateWindowExW(0, cls, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, self, nullptr); if (!w) return;
        SetWindowLongPtrW(w, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this)); std::lock_guard<std::mutex> l(m); window = w;
    }
    void closeWindow() {
        HWND w; { std::lock_guard<std::mutex> l(m); w = window; window = nullptr; target = nullptr; jobs.clear(); } if (!w) return;
        SetWindowLongPtrW(w, GWLP_USERDATA, 0); if (!DestroyWindow(w)) SetWindowLongPtrW(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&DefWindowProcW));
        HMODULE self = nullptr; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&Impl::proc), &self);
        UnregisterClassW(L"Theremin53Kontrol", self); // fails as long as another instance has its window
    }
};
using ClientPtr = std::shared_ptr<Client::Impl>;

// ---------------------------------------------------------------- what the keyboard shows and does
namespace {
struct Sound { std::string name, brief; std::array<float, kValues> v; };
class Surface {
public:
    Surface(ClientPtr c, const std::atomic<bool>& stop) : cl(std::move(c)), halt(stop), o(stop) {
        loadSounds(); read(vals, title); find(); for (Millis& t : touched) t = -100000; for (bool& b : held) b = false; for (float& a : acc) a = -1;
        o.send(o.note("client_set_page", 1).i(o.ix("parameter"))); redraw(); light(); offer(); note("connected to " + o.serial);
    }
    ~Surface() { for (uint32_t i = 0; i < kParamInCount; ++i) if (held[i]) cl->post({ Job::End, i, 0, {}, {} }); }
    void use(ClientPtr c) { // another instance has the keyboard now
        if (c == cl) return; for (uint32_t i = 0; i < kParamInCount; ++i) if (held[i]) { held[i] = false; cl->post({ Job::End, i, 0, {}, {} }); }
        cl = std::move(c); for (Millis& t : touched) t = -100000; read(vals, title); find(); page(); light(); offer(); o.focus();
    }
    void work() {
        Val m; for (bool any = o.poll(m, 20); any; any = o.poll(m, 0)) handle(m);
        sync(); joystick(); tend();
    }
private:
    ClientPtr cl; const std::atomic<bool>& halt; Service o; std::unique_ptr<DawPort> daw; std::vector<Sound> sounds;
    float vals[kCount] {}, acc[kCount]; Millis touched[kCount]; bool held[kCount]; std::string title, image; Look drawn; Millis stale = 0, dawTried = -100000, navTime = 0, focused = 0, greeted = -100000, listed = 0, usedSeen = 0, away = 0; int navFrom = 0;
    int keyShown = -1, scaleShown = -1, soundShown = -1; float outShown = 1000; int section = 0, position = 0; bool active = true;

    void loadSounds() {
        listed = now(); sounds.clear(); for (uint32_t i = 0; i < kNumFactory; ++i) { Sound s { kPresets[i].name, kShort[i], {} }; std::copy(kPresets[i].v, kPresets[i].v + kValues, s.v.begin()); sounds.push_back(s); }
        for (const auto& u : t53user::loadAll()) { if (sounds.size() >= 250) break; Sound s { u.name, {}, {} }; size_t n = 0, k = 0; while (n < u.name.size() && k < 8) { ++n; while (n < u.name.size() && (u.name[n] & 0xC0) == 0x80) ++n; ++k; } s.brief = u.name.substr(0, n); std::copy(u.v, u.v + kValues, s.v.begin()); sounds.push_back(s); }
    }
    bool read(float* v, std::string& name) const { std::lock_guard<std::mutex> l(cl->m); if (!cl->target) return false; for (uint32_t i = 0; i < kParamInCount; ++i) v[i] = cl->target->value(i); name = cl->sound; return true; }
    int indexOf(const std::string& n) const { for (size_t i = 0; i < sounds.size(); ++i) if (sounds[i].name == n) return int(i); return -1; }
    void find() { const int n = indexOf(title); if (n >= 0) vals[kSound] = float(n); }
    const Sound& sound() const { return sounds[size_t(vals[kSound])]; }
    float lo(uint32_t i) const { return i == kSound ? 0 : kInfo[i].min; } float hi(uint32_t i) const { return i == kSound ? float(sounds.size() - 1) : kInfo[i].max; }
    bool whole(uint32_t i) const { return i == kSound || kInfo[i].isInt; } bool isLog(uint32_t i) const { return i != kSound && kInfo[i].log; } bool isSwitch(uint32_t i) const { return i != kSound && kInfo[i].unit == uSwitch; }
    float toKnob(uint32_t i, float v) const { v = std::min(hi(i), std::max(lo(i), v)); return isLog(i) ? std::log(v / lo(i)) / std::log(hi(i) / lo(i)) : (v - lo(i)) / (hi(i) - lo(i)); }
    float fromKnob(uint32_t i, float k) const { k = std::min(1.f, std::max(0.f, k)); const float v = isLog(i) ? lo(i) * std::pow(hi(i) / lo(i), k) : lo(i) + k * (hi(i) - lo(i)); return whole(i) ? std::floor(v + .5f) : std::min(hi(i), std::max(lo(i), v)); }

    std::string text(uint32_t i) const {
        const float v = vals[i]; char b[48]; if (i == kSound) return sound().brief; const int n = int(v + .5f);
        switch (kInfo[i].unit) {
        case uNote: std::snprintf(b, sizeof b, "%s%d", kKeyNames[n % 12], n / 12 - 1); break;
        case uOct: std::snprintf(b, sizeof b, "%d oct", n); break;
        case uKey: return kKeyNames[n % 12]; case uScale: return kScaleNames[n % kNumScales];
        case uSwitch: return i == kMidiVol ? (n ? "from hand" : "from keys") : n ? "On" : "Off";
        case uMs: if (i == kDelTime && vals[kDelaySync] > .5f) return kDivNames[std::min(kNumDiv - 1, int(toKnob(i, v) * (kNumDiv - 1) + .5f))]; std::snprintf(b, sizeof b, v >= 1000 ? "%.2f s" : "%.0f ms", double(v >= 1000 ? v / 1000 : v)); break;
        case uCutoff: std::snprintf(b, sizeof b, v >= 1000 ? "%.1f kHz" : "%.0f Hz", double(v >= 1000 ? v / 1000 : v)); break;
        case uHz: std::snprintf(b, sizeof b, "%.1f Hz", double(v)); break; case uSec: std::snprintf(b, sizeof b, "%.1f s", double(v)); break;
        case uDb: std::snprintf(b, sizeof b, "%+.1f dB", double(v)); break; case uCents: std::snprintf(b, sizeof b, "%.0f ct", double(v)); break;
        default: std::snprintf(b, sizeof b, "%.0f %%", double(v * 100)); }
        return b;
    }
    const char* kind(uint32_t i) const { return isSwitch(i) ? "toggle_parameter" : whole(i) ? "discrete_parameter" : "continuous_parameter"; }
    // the service reads field names inside the parameter list of a page as text, everywhere else as numbers
    void key(Out& b, const char* n, bool plain = false) const { if (plain) b.s(n); else b.i(o.ix(n)); }
    void value(Out& b, uint32_t i, bool plain) const {
        b.map(2); if (isSwitch(i)) { key(b, "value", plain); b.flag(vals[i] > .5f); } else if (whole(i)) { key(b, "index", plain); b.i(int(vals[i] - lo(i) + .5f)); } else { key(b, "value", plain); b.d(double(toKnob(i, vals[i]))); }
        key(b, "display_value", plain); b.s(text(i));
    }
    void color(Out& b, int r, int g, int bl) const { b.map(4); key(b, "r"); b.i(r); key(b, "g"); b.i(g); key(b, "b"); b.i(bl); key(b, "is_rgb565"); b.flag(false); }
    void view(Out& b) const { b.map(2); key(b, "view_address"); b.map(1); key(b, "nks2_view_address"); b.map(3); key(b, "group_index"); b.nil(); key(b, "section_index"); b.i(section); key(b, "parameter_index"); b.i(position); key(b, "force_host_viewstate"); b.flag(false); }
    void page() {
        Out b = o.note("client_parameter_page_set_data", 1); b.map(3); key(b, "plugin_data"); b.map(5); key(b, "name"); b.s("Theremin 53"); key(b, "background"); b.bin(image); key(b, "parameters");
        size_t n = 0; for (const Page& p : kPages) for (const int i : p.id) n += i >= 0; b.map(n);
        for (const Page& p : kPages) for (const int x : p.id) { if (x < 0) continue; const uint32_t i = uint32_t(x); const bool list = whole(i) && !isSwitch(i);
            b.i(x).map(1).s(kind(i)).map(list ? 3 : 2).s("parameter_value"); value(b, i, true); b.s("parameter_style").map(1).s(isSwitch(i) && i != kMidiVol ? "power_parameter_style" : whole(i) ? "value_parameter_style" : "knob_parameter_style").nil();
            if (list) b.s("parameter_metadata").map(1).s("num_values").i(int(hi(i) - lo(i)) + 1); }
        key(b, "plugin_color"); color(b, 111, 150, 130); key(b, "nks_control_color"); color(b, 214, 74, 52);
        key(b, "device_owned_viewstate"); view(b);
        key(b, "host_owned_viewstate"); b.map(2); key(b, "nks1_layout"); b.nil(); key(b, "nks2_layout"); b.map(2); key(b, "performance_mode"); b.arr(sizeof kPages / sizeof kPages[0]);
        for (const Page& p : kPages) { b.map(2); key(b, "section_name"); b.s(p.name); key(b, "parameters"); b.arr(8); for (const int i : p.id) { if (i < 0) { b.nil(); continue; } b.map(2); key(b, "id"); b.i(i); key(b, "name"); b.s(label(uint32_t(i))); } }
        key(b, "groups"); b.arr(0); o.send(b);
    }
    void show(uint32_t i) { Out b = o.note("client_parameter_page_set_parameter_value", 2); b.i(int(i)).map(1); key(b, kind(i)); value(b, i, false); o.send(b); if (i == kDelaySync) show(kDelTime); }
    Look look() const { Look l; l.name = title; l.low = int(vals[kLowNote] + .5f); l.octaves = int(vals[kRange] + .5f); const auto& v = sound().v; l.wave = v[kWave - kFirst]; l.voice = v[kVoice - kFirst]; l.drive = v[kDrive - kFirst]; return l; }
    void pause(int ms) { for (int i = 0; i < ms && !halt; i += 10) Sleep(10); }
    // new header; the display goes black for a moment, so only when the drawing really changes
    void redraw() { drawn = look(); image = o.asset(picture(drawn)); pause(150); page(); stale = 0; }
    void light() {
        const int k = int(vals[kKey] + .5f), s = int(vals[kScale] + .5f); if (k == keyShown && s == scaleShown) return; keyShown = k; scaleShown = s; constexpr int kRoot = 1 << 2 | 2, kTone = 7 << 2 | 1; // red bright, green medium
        Out b = o.note("client_lightguide_set_leds", 1); b.map(1); key(b, "client_midi_addressing"); b.arr(128);
        for (int n = 0; n < 128; ++n) { const int d = (n - k + 120) % 12; b.arr(2).i(n).i(d == 0 ? kRoot : kScaleMask[s] >> d & 1 ? kTone : 0); } o.send(b);
    }
    // what the 4D encoder needs before it reports anything: a list to walk through and a master volume
    void offer() {
        const int n = int(vals[kSound]); const float out = std::round(vals[kOutput] * 10) / 10; if (n == soundShown && out == outShown) return; const bool first = soundShown < 0, moved = n != soundShown; soundShown = n; outShown = out;
        static const char* const none[] = { "transport_section_state", "undo_state", "current_track_number", "status_message", "tempo", "dawcontrol_plugin_identifier", "active_keyswitch", "quantize_state", "host_pad_mode", "selected_sound_id", "plugin_identifier" };
        Out b = o.note("client_set_host_owned_instance_client_state", 1); b.map(sizeof none / sizeof none[0] + 5); for (const char* k : none) { key(b, k); b.nil(); }
        key(b, "current_preset_name"); b.s(title); key(b, "current_track_name"); b.s("Theremin 53"); key(b, "master_volume"); b.d(double(out)); key(b, "smartplay_enabled"); b.flag(false); key(b, "browser_enabled"); b.flag(false); o.send(b);
        if (first) {
            Out c = o.note("client_plugin_chain_set_data", 1); c.map(2); key(c, "plugins"); c.arr(sounds.size());
            for (const Sound& s : sounds) { std::string u = sha256("theremin53." + s.name).substr(0, 16); u[6] = char((u[6] & 15) | 0x50); u[8] = char((u[8] & 63) | 0x80);
                c.map(9); key(c, "name"); c.s(s.name); key(c, "identifier"); c.bin(u); for (const char* k : { "can_bypass", "bypass_enabled", "can_remove", "can_move_forward", "can_move_backward" }) { key(c, k); c.flag(false); } key(c, "type"); c.nil(); key(c, "supported_nks_version"); c.nil(); }
            key(c, "current_plugin_index"); c.i(n); o.send(c);
        } else if (moved) o.send(o.note("client_plugin_chain_set_index", 1).i(n));
    }

    // ---------------------------------------------------------------- from the keyboard
    void choose(int n) { const Sound& s = sounds[size_t(n)]; vals[kSound] = float(n); title = s.name; for (uint32_t i = kFirst; i < kParamInCount; ++i) acc[i] = -1; cl->post({ Job::Load, 0, 0, s.name, s.v }); }
    void turn(uint32_t i, float k, bool relative) {
        const Millis t = now(); if (relative) k += acc[i] >= 0 && t - touched[i] < 1500 ? acc[i] : toKnob(i, vals[i]);
        k = std::min(1.f, std::max(0.f, k)); acc[i] = k; touched[i] = t; refocus(); const float v = fromKnob(i, k); if (v == vals[i]) return;
        if (i == kSound) choose(int(v)); else { vals[i] = v; if (!held[i]) { held[i] = true; cl->post({ Job::Begin, i, 0, {}, {} }); } cl->post({ Job::Set, i, v, {}, {} }); }
        show(i); light();
    }
    // the keyboard may report one push on both ways; the second report within a moment is the same push
    void step(int n, int from) { const Millis t = now(); if (!n || (navFrom != from && t - navTime < 250)) return; navFrom = from; navTime = t; turn(kSound, std::min(hi(kSound), std::max(0.f, vals[kSound] + float(n))) / hi(kSound), false); }
    void reload() { choose(int(vals[kSound])); touched[kSound] = now(); refocus(); }
    void refocus() { if (active || now() - focused < 1000) return; focused = now(); o.focus(); }

    void act(const std::string& k, const Val& a) {
        const auto starts = [&](const char* s) { return k.compare(0, std::strlen(s), s) == 0; }; const auto ends = [&](const char* s) { const size_t n = std::strlen(s); return k.size() >= n && k.compare(k.size() - n, n, s) == 0; };
        if (k == "plugin_chain_navigate" || starts("browser_navigate_")) { if (a.number()) step(int(a.num()), 1); }
        else if (k == "browser_load_next_sound") step(1, 1); else if (k == "browser_load_previous_sound") step(-1, 1);
        else if (starts("daw_navigate_track")) step(o.name(a).find("backward") != std::string::npos ? -1 : 1, 1);
        else if (k == "master_volume_change") { if (a.number()) turn(kOutput, float(std::fabs(a.num()) < .3 ? a.num() : a.num() / 48), true); }
        else if (ends("set_page_index")) { const Val* n = o.field(a, "nks2_view_address"); const Val& w = n ? *n : a; if (const Val* s = o.field(w, "section_index")) { section = std::min(4, std::max(0, int(s->num()))); const Val* q = o.field(w, "parameter_index"); position = q ? std::min(7, std::max(0, int(q->num()))) : 0; Out b = o.note("client_parameter_page_set_device_owned_viewstate", 1); view(b); o.send(b); } }
        else if (a.k == Val::Arr && a.a.size() == 2 && a.a[0].k == Val::Int && a.a[0].i >= 0 && a.a[0].i < int(kCount)) {
            const uint32_t i = uint32_t(a.a[0].i); const float x = float(a.a[1].num());
            if (ends("value_change")) turn(i, std::isfinite(x) ? x : 0, true); else if (ends("value_set")) turn(i, a.a[1].k == Val::Bool ? float(a.a[1].i) : std::isfinite(x) ? x : 0, false);
            else if (ends("erp_touched")) { if (a.a[1].truth()) acc[i] = -1; }
        }
    }
    void walk(const Val& v) { // actions can be wrapped in several layers
        if (v.k == Val::Arr) { for (const Val& x : v.a) walk(x); return; } if (v.k != Val::Map) return;
        for (size_t i = 0; i + 1 < v.a.size(); i += 2) { const std::string& k = o.name(v.a[i]); if (k.compare(0, 7, "plugin_") == 0 || k.compare(0, 8, "browser_") == 0 || k.compare(0, 4, "daw_") == 0 || k.compare(0, 7, "master_") == 0) act(k, v.a[i + 1]); else walk(v.a[i + 1]); }
    }
    void handle(const Val& m) {
        if (m.k != Val::Arr || m.a.size() < 3) return; if (m.a[0].i == 1) { if (m.a.size() > 2 && m.a[2].k != Val::Nil) note("the service reports an error: " + m.a[2].s); return; } if (m.a[0].i != 2) return;
        const std::string& k = o.name(m.a[1]); const Val& a = m.a[2];
        if (k == "device_disconnected") { for (const Val& d : a.a) { const Val* q = o.field(d, "serialnumber"); if (q && q->s == o.serial) throw Lost("the keyboard was switched off"); } return; }
        if (k == "active_instance_client_changed") { // greeting the DAW port hands the display to the generic page once; it is taken back only then
            active = a.k == Val::Arr && a.a.size() > 1 && a.a[1].s == o.id;
            if (active) away = 0; else if (!away && a.k == Val::Arr && a.a.size() > 1 && a.a[1].k == Val::Str) away = now(); // another plugin is shown
            if (!active && a.a.size() > 1 && a.a[1].k == Val::Nil && now() - greeted < 5000) { focused = now(); o.focus(); } return; }
        walk(a);
    }
    void joystick() {
        const Millis t = now();
        // the encoder belongs to the plugin on the display: while that is another one it is released and not listened to
        if (away) { if (daw && t - away > 300) { daw.reset(); dawTried = -100000; note("encoder released"); } else if (daw) daw->take(); return; }
        if (!daw) { if (t - dawTried < 10000) return; const bool first = dawTried < 0; dawTried = t; try { daw.reset(new DawPort); greeted = t; } catch (const Lost& e) { if (first) note(e.what()); return; } }
        for (const auto& e : daw->take()) {
            // on other channels the encoder speaks for a control surface: another program has ended the greeting, so greet again
            if (e[0] != 0xBF) { if (t - greeted > 1000) { greeted = t; daw->greet(); note("encoder lost, greeting again"); } continue; }
            const int n = e[1], v = e[2]; const bool back = v >= 64;
            if (n == 1) { greeted = now(); daw->answer(); note("encoder ready"); }
            else if (n == 0x30 || n == 0x36) step(back ? -1 : 1, 2);
            else if (n == 0x32) { acc[kLowNote] = -1; turn(kLowNote, toKnob(kLowNote, std::min(72.f, std::max(24.f, vals[kLowNote] + (back ? 12.f : -12.f)))), false); }
            else if (n == 0x34) turn(kOutput, float(back ? v - 128 : v) / 96, true); // half a decibel per step
            else if (n == 0x60 && v) reload();
        }
    }

    // ---------------------------------------------------------------- from the plugin
    void sync() {
        float v[kParamInCount]; std::string name; if (!read(v, name)) return; const Millis t = now(); const bool choosing = t - touched[kSound] < kHold;
        if (!choosing && name != title) { title = name; int n = indexOf(name); if (n < 0 && t - listed > 2000) { loadSounds(); if (vals[kSound] >= float(sounds.size())) vals[kSound] = 0; soundShown = -1; page(); n = indexOf(name); } if (n >= 0 && float(n) != vals[kSound]) { vals[kSound] = float(n); show(kSound); } }
        for (uint32_t i = 0; i < kParamInCount; ++i) {
            if (t - touched[i] < kHold) continue; if (held[i]) { held[i] = false; cl->post({ Job::End, i, 0, {}, {} }); }
            if (std::fabs(toKnob(i, v[i]) - toKnob(i, vals[i])) > 2e-5f) { vals[i] = v[i]; show(i); }
        }
        light();
    }
    void tend() {
        const Millis t = now(); const Millis u = std::max(cl->worked.load(), cl->played.load()); if (u > usedSeen) { usedSeen = u; refocus(); }
        const auto fresh = [&](uint32_t i) { return t - touched[i] < 100; };
        if (look() == drawn) stale = 0; else if (!stale || fresh(kSound) || fresh(kLowNote) || fresh(kRange)) stale = t; else if (t - stale > 600) redraw();
        offer();
    }
};

// ---------------------------------------------------------------- the connection all instances share
class Link {
public:
    // never deleted: at the end of a program that does not clean up its plugins Windows stops the thread by itself
    static Link& get() { static Link* const l = new Link; return *l; }
    void add(const ClientPtr& c) { std::lock_guard<std::mutex> life(lifecycle); { std::lock_guard<std::mutex> l(m); clients.push_back(c); } if (!worker.joinable()) { stop = false; worker = std::thread([this] { run(); }); } }
    void remove(const ClientPtr& c) {
        std::lock_guard<std::mutex> life(lifecycle); bool last; { std::lock_guard<std::mutex> l(m); clients.erase(std::remove(clients.begin(), clients.end(), c), clients.end()); last = clients.empty(); }
        if (last && worker.joinable()) { { std::lock_guard<std::mutex> l(m); stop = true; } wake.notify_all(); worker.join(); }
    }
private:
    std::mutex lifecycle, m; std::condition_variable wake; std::vector<ClientPtr> clients; std::atomic<bool> stop { false }; std::thread worker;
    void sleep(int ms) { std::unique_lock<std::mutex> l(m); wake.wait_for(l, std::chrono::milliseconds(ms), [this] { return stop.load(); }); }
    // the instance whose window was used last; while the transport stands, also the one that is being played
    ClientPtr choose(const ClientPtr& cur) {
        std::lock_guard<std::mutex> l(m); ClientPtr best; for (const auto& c : clients) if (c == cur) best = c;
        for (const auto& c : clients) { if (!c->ran || c == best) continue; if (!best) { best = c; continue; } const Millis b = std::max(best->worked.load(), best->played.load()); if (c->worked > b || c->played > b + 300) best = c; }
        return best;
    }
    static bool off() { std::error_code ec; return std::filesystem::exists(folder() / "no-keyboard.txt", ec); }
    void run() {
        const HANDLE only = CreateMutexW(nullptr, FALSE, L"Local\\Theremin53Kontrol"); bool mine = false; ClientPtr cur; std::string said; // only one program at a time
        const char* const e = std::getenv("T53_KONTROL"); const bool always = e && !std::strcmp(e, "always"); // for tests without a keyboard
        while (!stop) {
            cur = choose(cur); if (!cur) { sleep(200); continue; }
            if (off() || !(always || keyboardThere())) { sleep(1500); continue; }
            if (!mine) { const DWORD r = only ? WaitForSingleObject(only, 0) : WAIT_OBJECT_0; mine = r == WAIT_OBJECT_0 || r == WAIT_ABANDONED; if (!mine) { sleep(1500); continue; } }
            try {
                if (startService()) { note("connection service started"); sleep(3000); if (stop) break; }
                Surface s(cur, stop); said.clear(); Millis looked = now();
                while (!stop) { const ClientPtr c = choose(cur); if (!c) break; if (c != cur) { cur = c; s.use(c); } s.work(); if (now() - looked > 2000) { looked = now(); if (off()) break; } }
            } catch (const std::exception& x) { if (said != x.what()) note(said = x.what()); sleep(2000); }
            if (mine && !stop && !off()) continue; if (mine) { if (only) ReleaseMutex(only); mine = false; }
        }
        if (mine && only) ReleaseMutex(only); if (only) CloseHandle(only); note("end");
    }
};
}

Client::Client(Target& t) : d(std::make_shared<Impl>(t)) {}
Client::~Client() { if (!d->window) return; Link::get().remove(d); d->closeWindow(); }
void Client::activated() { if (d->window) return; d->openWindow(); if (d->window) Link::get().add(d); }
void Client::soundName(const char* n) { std::lock_guard<std::mutex> l(d->m); d->sound = n ? n : ""; }
void Client::used() noexcept { d->worked = now(); }
void Client::audio(bool notes, bool playing) noexcept { if (!d->ran.load(std::memory_order_relaxed)) d->ran = true; if (notes && !playing) d->played.store(now(), std::memory_order_relaxed); }
}
#endif
