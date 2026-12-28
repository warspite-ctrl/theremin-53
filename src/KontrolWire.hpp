// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Vintage63 and contributors
// Theremin 53 - the two ways to a Kontrol S-Series MK3 on Windows: NI's connection service (display, knobs, lights) and the
// keyboard's own DAW port (4D encoder). Only included by KontrolMk3.cpp.
// The service speaks msgpack-rpc over a local socket: 16 bytes client id, then <uint32 length><message>. Methods and fields are
// numbers, indices into the symbol registry of its first answer (notes: github.com/tillt/KompleteSynthesia, discussion 29).
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <tlhelp32.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace t53kontrol {
struct Lost : std::runtime_error { using std::runtime_error::runtime_error; };

// ---------------------------------------------------------------- msgpack
class Out {
public:
    std::string b;
    Out& nil() { return u8(0xC0); }
    Out& flag(bool x) { return u8(x ? 0xC3 : 0xC2); }
    Out& i(int64_t x) {
        if (x >= 0) { if (x < 128) return u8(int(x)); if (x < 256) return u8(0xCC).be(uint64_t(x), 1); if (x < 65536) return u8(0xCD).be(uint64_t(x), 2); if (x < 4294967296LL) return u8(0xCE).be(uint64_t(x), 4); return u8(0xCF).be(uint64_t(x), 8); }
        return x >= -32 ? u8(int(x) & 255) : u8(0xD3).be(uint64_t(x), 8);
    }
    Out& d(double x) { uint64_t u; std::memcpy(&u, &x, 8); return u8(0xCB).be(u, 8); }
    Out& s(const std::string& x) { const size_t n = x.size(); if (n < 32) u8(0xA0 | int(n)); else if (n < 256) u8(0xD9).be(n, 1); else u8(0xDA).be(n, 2); b += x; return *this; }
    Out& bin(const std::string& x) { const size_t n = x.size(); if (n < 256) u8(0xC4).be(n, 1); else if (n < 65536) u8(0xC5).be(n, 2); else u8(0xC6).be(n, 4); b += x; return *this; }
    Out& arr(size_t n) { return n < 16 ? u8(0x90 | int(n)) : u8(0xDC).be(n, 2); }
    Out& map(size_t n) { return n < 16 ? u8(0x80 | int(n)) : u8(0xDE).be(n, 2); }
private:
    Out& u8(int x) { b += char(x); return *this; }
    Out& be(uint64_t x, int n) { while (n--) b += char(x >> (8 * n) & 255); return *this; }
};
struct Val {
    enum Kind { Nil, Bool, Int, Real, Str, Arr, Map } k = Nil;
    int64_t i = 0; double r = 0; std::string s; std::vector<Val> a; // Map: key, value, key, value ...
    bool number() const { return k == Int || k == Real; }
    double num() const { return k == Int ? double(i) : k == Real ? r : 0; }
    bool truth() const { return (k == Bool || k == Int) && i != 0; }
};
class In {
public:
    In(const std::string& t) : p(reinterpret_cast<const uint8_t*>(t.data())), e(p + t.size()) {}
    Val get(int depth = 0) {
        if (depth > 32) throw Lost("message nested too deeply"); const int c = int(be(1)); Val v;
        if (c < 0x80) return integer(c); if (c >= 0xE0) return integer(c - 256);
        if (c < 0x90) return list(Val::Map, size_t(c & 15) * 2, depth); if (c < 0xA0) return list(Val::Arr, size_t(c & 15), depth); if (c < 0xC0) return str(size_t(c & 31));
        switch (c) {
        case 0xC0: return v; case 0xC2: case 0xC3: v.k = Val::Bool; v.i = c & 1; return v;
        case 0xC4: case 0xD9: return str(be(1)); case 0xC5: case 0xDA: return str(be(2)); case 0xC6: case 0xDB: return str(be(4));
        case 0xCA: { const uint32_t u = uint32_t(be(4)); float f; std::memcpy(&f, &u, 4); v.k = Val::Real; v.r = double(f); return v; }
        case 0xCB: { const uint64_t u = be(8); v.k = Val::Real; std::memcpy(&v.r, &u, 8); return v; }
        case 0xCC: return integer(int64_t(be(1))); case 0xCD: return integer(int64_t(be(2))); case 0xCE: return integer(int64_t(be(4))); case 0xCF: return integer(int64_t(be(8)));
        case 0xD0: return integer(int8_t(be(1))); case 0xD1: return integer(int16_t(be(2))); case 0xD2: return integer(int32_t(be(4))); case 0xD3: return integer(int64_t(be(8)));
        case 0xDC: return list(Val::Arr, be(2), depth); case 0xDD: return list(Val::Arr, be(4), depth); case 0xDE: return list(Val::Map, be(2) * 2, depth); case 0xDF: return list(Val::Map, be(4) * 2, depth);
        case 0xD4: case 0xD5: case 0xD6: case 0xD7: case 0xD8: return str(1 + (size_t(1) << (c - 0xD4))); case 0xC7: return str(1 + be(1)); case 0xC8: return str(1 + be(2)); case 0xC9: return str(1 + be(4)); // extension types
        default: throw Lost("unknown message"); }
    }
private:
    const uint8_t *p, *e;
    size_t be(int n) { if (e - p < n) throw Lost("message cut off"); uint64_t x = 0; while (n--) x = x << 8 | *p++; return size_t(x); }
    static Val integer(int64_t x) { Val v; v.k = Val::Int; v.i = x; return v; }
    Val str(size_t n) { if (size_t(e - p) < n) throw Lost("message cut off"); Val v; v.k = Val::Str; v.s.assign(reinterpret_cast<const char*>(p), n); p += n; return v; }
    Val list(Val::Kind k, size_t n, int depth) { if (size_t(e - p) < n) throw Lost("message cut off"); Val v; v.k = k; v.a.reserve(n); while (n--) v.a.push_back(get(depth + 1)); return v; }
};

// ---------------------------------------------------------------- handle of a picture
inline std::string sha256(const std::string& text) {
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 }; std::string m = text; m += char(0x80); while (m.size() % 64 != 56) m += char(0);
    for (int i = 7; i >= 0; --i) m += char(uint64_t(text.size()) * 8 >> (8 * i) & 255);
    const auto rot = [](uint32_t x, int n) { return x >> n | x << (32 - n); };
    for (size_t at = 0; at < m.size(); at += 64) {
        uint32_t w[64], v[8]; for (size_t i = 0; i < 16; ++i) { w[i] = 0; for (size_t j = 0; j < 4; ++j) w[i] = w[i] << 8 | uint8_t(m[at + i * 4 + j]); }
        for (int i = 16; i < 64; ++i) w[i] = w[i - 16] + w[i - 7] + (rot(w[i - 15], 7) ^ rot(w[i - 15], 18) ^ w[i - 15] >> 3) + (rot(w[i - 2], 17) ^ rot(w[i - 2], 19) ^ w[i - 2] >> 10);
        std::memcpy(v, h, sizeof v);
        for (int i = 0; i < 64; ++i) { const uint32_t a = v[7] + (rot(v[4], 6) ^ rot(v[4], 11) ^ rot(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i], b = (rot(v[0], 2) ^ rot(v[0], 13) ^ rot(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            for (int j = 7; j > 0; --j) v[j] = v[j - 1]; v[4] += a; v[0] = a + b; }
        for (int i = 0; i < 8; ++i) h[i] += v[i];
    }
    std::string r; for (const uint32_t x : h) for (int i = 3; i >= 0; --i) r += char(x >> (8 * i) & 255); return r;
}

// ---------------------------------------------------------------- the service
class Service {
public:
    std::string id, serial;               // id: text form of our client id; serial: the keyboard
    explicit Service(const std::atomic<bool>& stop) : halt(stop) {
        WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w)) throw Lost("no sockets"); started = true;
        try { open(); } catch (...) { shut(); throw; }
    }
    ~Service() { shut(); }
    Service(const Service&) = delete; Service& operator=(const Service&) = delete;
    int ix(const char* name) const { const auto f = index.find(name); if (f == index.end()) throw Lost(std::string("the service does not know ") + name); return f->second; }
    const std::string& name(const Val& v) const { static const std::string none; return v.k == Val::Str ? v.s : v.k == Val::Int && v.i >= 0 && size_t(v.i) < reg.size() ? reg[size_t(v.i)] : none; }
    // value of a field, whether the key came as a number or as text
    const Val* field(const Val& m, const char* key) const { if (m.k == Val::Map) for (size_t i = 0; i + 1 < m.a.size(); i += 2) if (name(m.a[i]) == key) return &m.a[i + 1]; return nullptr; }
    // starts a message to the keyboard with n further arguments; send() finishes it
    Out note(const char* method, size_t n) const { Out o; o.arr(3).i(2).i(ix(method)).arr(2 + n).s(id).s(serial); return o; }
    void focus() { send(note("client_request_focus", 0)); }
    std::string asset(const std::string& file) { const std::string h = sha256(file); Out o; o.arr(3).i(2).i(ix("add_asset")).arr(2).bin(h).bin(file); send(o); return h; }
    void send(const Out& o) { const uint32_t n = uint32_t(o.b.size()); char head[4]; std::memcpy(head, &n, 4); put(std::string(head, 4) + o.b); }
    // waits up to ms for the next message
    bool poll(Val& v, int ms) {
        if (!early.empty()) { v = std::move(early.front()); early.erase(early.begin()); return true; }
        return read(v, ms);
    }
private:
    const std::atomic<bool>& halt; SOCKET s = INVALID_SOCKET; bool started = false; std::string buf; std::vector<std::string> reg; std::map<std::string, int> index; std::vector<Val> early; int calls = 0;
    void shut() { if (s != INVALID_SOCKET) closesocket(s); s = INVALID_SOCKET; if (started) WSACleanup(); started = false; }
    bool ready(bool write, int ms) { fd_set f; FD_ZERO(&f); FD_SET(s, &f); timeval t { ms / 1000, (ms % 1000) * 1000 }; const int r = select(0, write ? nullptr : &f, write ? &f : nullptr, nullptr, &t); if (r == SOCKET_ERROR) throw Lost("connection lost"); return r > 0; }
    void put(const std::string& d) {
        size_t at = 0; int quiet = 0;
        while (at < d.size()) { if (halt) throw Lost("stopped"); if (!ready(true, 50)) { if (++quiet > 60) throw Lost("the service does not read"); continue; }
            const int n = ::send(s, d.data() + at, int(std::min<size_t>(d.size() - at, 65536)), 0); if (n > 0) { at += size_t(n); quiet = 0; } else if (WSAGetLastError() != WSAEWOULDBLOCK) throw Lost("connection lost"); }
    }
    bool read(Val& v, int ms) {
        const ULONGLONG end = GetTickCount64() + ULONGLONG(ms);
        for (;;) {
            if (buf.size() >= 4) { uint32_t n; std::memcpy(&n, buf.data(), 4); if (n > (64u << 20)) throw Lost("message too long"); if (buf.size() >= 4 + size_t(n)) { const std::string m = buf.substr(4, n); buf.erase(0, 4 + size_t(n)); v = In(m).get(); return true; } }
            const ULONGLONG now = GetTickCount64(); if (halt) return false; const int left = now < end ? int(std::min<ULONGLONG>(end - now, 50)) : 0;
            if (!ready(false, left)) { if (now >= end) return false; continue; }
            char c[65536]; const int n = recv(s, c, sizeof c, 0); if (n > 0) buf.append(c, size_t(n)); else if (n == 0 || WSAGetLastError() != WSAEWOULDBLOCK) throw Lost("the service has closed the connection");
        }
    }
    Val request(const Out& o, int n) {
        send(o); const ULONGLONG end = GetTickCount64() + 4000; Val v;
        while (GetTickCount64() < end && !halt) if (read(v, 200)) { if (v.k == Val::Arr && v.a.size() == 4 && v.a[0].i == 1 && v.a[1].i == n) { if (v.a[2].k != Val::Nil) throw Lost("the service refuses"); return v.a[3]; } early.push_back(std::move(v)); }
        throw Lost("no answer from the service");
    }
    void open() {
        wchar_t pub[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"PUBLIC", pub, MAX_PATH); std::wstring path = n && n < MAX_PATH ? pub : L"C:\\Users\\Public"; path += L"\\Documents\\Native Instruments\\com.native-instruments.odr_agent.kks";
        struct { unsigned short family; char path[108]; } a {}; a.family = 1; // AF_UNIX
        if (!WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, a.path, sizeof a.path, nullptr, nullptr)) throw Lost("path too long");
        s = socket(1, SOCK_STREAM, 0); if (s == INVALID_SOCKET) throw Lost("no local socket"); if (connect(s, reinterpret_cast<const sockaddr*>(&a), int(sizeof a))) throw Lost("the service is not running");
        u_long on = 1; ioctlsocket(s, long(FIONBIO), &on);
        std::random_device rnd; std::string raw; for (int i = 0; i < 16; ++i) raw += char(rnd() & 255); raw[6] = char((raw[6] & 15) | 64); raw[8] = char((raw[8] & 63) | 128);
        for (int i = 0; i < 16; ++i) { char h[4]; std::snprintf(h, sizeof h, "%02x", unsigned(uint8_t(raw[size_t(i)]))); if (i == 4 || i == 6 || i == 8 || i == 10) id += '-'; id += h; }
        put(raw); Out o; o.arr(4).i(0).i(++calls).s("instance_hello").arr(2).s(id).map(2).s("client_info").map(3).s("name").s("Theremin 53").s("version").s("1.0.0").s("type").s("standalone").s("ipc_protocol_version").s("2.2.0");
        const Val hello = request(o, calls); const Val* list = field(hello, "symbol_registry"); if (!list || list->k != Val::Arr) throw Lost("unknown kind of service");
        for (const Val& v : list->a) { reg.push_back(v.s); index.emplace(v.s, int(reg.size()) - 1); }
        if (const Val* dev = field(hello, "available_devices")) for (const Val& d : dev->a) { const Val *p = field(d, "product"), *q = field(d, "serialnumber"); if (q && q->k == Val::Str && (!p || (p->s.find("KONTROL S") != std::string::npos && p->s.find("MK3") != std::string::npos))) { serial = q->s; break; } }
        if (serial.empty()) throw Lost("no keyboard at the service");
        Out c; c.arr(4).i(0).i(++calls).i(ix("connect_device")).arr(2).s(id).s(serial); if (!request(c, calls).truth()) throw Lost("the keyboard is not available"); focus();
    }
};

// ---------------------------------------------------------------- the DAW port: control changes on channel 16 after a greeting
inline bool isKeyboard(const wchar_t* n) { return std::wcsstr(n, L"KONTROL S") && std::wcsstr(n, L"MK3"); }
inline bool keyboardThere() { MIDIINCAPSW c; for (UINT i = 0, n = midiInGetNumDevs(); i < n; ++i) if (midiInGetDevCapsW(i, &c, sizeof c) == MMSYSERR_NOERROR && isKeyboard(c.szPname)) return true; return false; }
class DawPort {
public:
    DawPort() {
        // Windows calls the second port of a device MIDIIN2 (name) and MIDIOUT2 (name)
        UINT a = UINT(-1), b = UINT(-1); MIDIINCAPSW ic; MIDIOUTCAPSW oc;
        for (UINT i = 0, n = midiInGetNumDevs(); i < n; ++i) if (midiInGetDevCapsW(i, &ic, sizeof ic) == MMSYSERR_NOERROR && isKeyboard(ic.szPname) && std::wcsstr(ic.szPname, L"IN2 (")) { a = i; break; }
        for (UINT i = 0, n = midiOutGetNumDevs(); i < n; ++i) if (midiOutGetDevCapsW(i, &oc, sizeof oc) == MMSYSERR_NOERROR && isKeyboard(oc.szPname) && std::wcsstr(oc.szPname, L"OUT2 (")) { b = i; break; }
        if (a == UINT(-1) || b == UINT(-1)) throw Lost("DAW port not found");
        if (midiInOpen(&in, a, reinterpret_cast<DWORD_PTR>(&DawPort::incoming), reinterpret_cast<DWORD_PTR>(this), CALLBACK_FUNCTION)) throw Lost("DAW port in use by another program");
        if (midiOutOpen(&out, b, 0, 0, CALLBACK_NULL)) { midiInClose(in); throw Lost("DAW port in use by another program"); }
        midiInStart(in); greet();
    }
    ~DawPort() { cc(2, 0); midiInStop(in); midiInReset(in); midiInClose(in); midiOutClose(out); }
    DawPort(const DawPort&) = delete; DawPort& operator=(const DawPort&) = delete;
    void greet() { cc(1, 4); }
    // what the keyboard wants to know after it has answered the greeting: host and tempo, and that all directions are available
    void answer() { sysex({ 7, 1, 0, 'R', 'E', 'A', 'P', 'E', 'R' }); std::vector<uint8_t> t { 0x19, 0, 0 }; const uint32_t ns = 60000000; for (int i = 0; i < 5; ++i) t.push_back(uint8_t(ns >> (7 * i) & 127)); sysex(t); cc(0x30, 3); cc(0x32, 3); }
    std::vector<std::array<uint8_t, 3>> take() { std::vector<std::array<uint8_t, 3>> r; std::lock_guard<std::mutex> l(m); r.swap(q); return r; }
private:
    HMIDIIN in {}; HMIDIOUT out {}; std::mutex m; std::vector<std::array<uint8_t, 3>> q;
    static void CALLBACK incoming(HMIDIIN, UINT msg, DWORD_PTR self, DWORD_PTR p, DWORD_PTR) { if (msg != MIM_DATA) return; auto* d = reinterpret_cast<DawPort*>(self); std::lock_guard<std::mutex> l(d->m); if (d->q.size() < 1000) d->q.push_back({ uint8_t(p), uint8_t(p >> 8), uint8_t(p >> 16) }); }
    void cc(int n, int v) { midiOutShortMsg(out, DWORD(0xBF | n << 8 | v << 16)); }
    void sysex(std::vector<uint8_t> body) {
        std::vector<uint8_t> raw { 0xF0, 0, 0x21, 9, 0, 0, 0x44, 0x43, 1, 0 }; raw.insert(raw.end(), body.begin(), body.end()); raw.push_back(0xF7);
        MIDIHDR h {}; h.lpData = reinterpret_cast<LPSTR>(raw.data()); h.dwBufferLength = h.dwBytesRecorded = DWORD(raw.size());
        if (midiOutPrepareHeader(out, &h, sizeof h)) return; if (!midiOutLongMsg(out, &h, sizeof h)) for (int i = 0; i < 250 && !(const_cast<volatile DWORD&>(h.dwFlags) & MHDR_DONE); ++i) Sleep(2);
        if (midiOutUnprepareHeader(out, &h, sizeof h) == MIDIERR_STILLPLAYING) { midiOutReset(out); midiOutUnprepareHeader(out, &h, sizeof h); }
    }
};

// Windows starts the service together with NI's other programs; if none of them runs, this does it. True if it was started.
inline bool startService() {
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (snap == INVALID_HANDLE_VALUE) return false; PROCESSENTRY32W e; e.dwSize = sizeof e; bool runs = false;
    for (BOOL ok = Process32FirstW(snap, &e); ok && !runs; ok = Process32NextW(snap, &e)) runs = _wcsicmp(e.szExeFile, L"NIHardwareConnectionService.exe") == 0;
    CloseHandle(snap); if (runs) return false; wchar_t dir[MAX_PATH]; const DWORD n = GetEnvironmentVariableW(L"CommonProgramFiles", dir, MAX_PATH); if (!n || n >= MAX_PATH) return false;
    const std::wstring exe = std::wstring(dir) + L"\\Native Instruments\\Hardware\\Hardware Connection Service\\NIHardwareConnectionService.exe"; if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    STARTUPINFOW si {}; si.cb = sizeof si; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE; PROCESS_INFORMATION pi {}; std::wstring cmd = L"\"" + exe + L"\"";
    if (!CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, nullptr, &si, &pi)) return false; CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return true;
}
}
