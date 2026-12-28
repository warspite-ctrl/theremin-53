# Theremin 53

A free, open source theremin for your DAW (VST3 for Windows and macOS, Audio Unit for macOS). Play it with MIDI notes,
with drawn automation curves, or with the mouse. From concert hall and surf rock to flying saucers and doom.

![Theremin 53 while playing](docs/screenshot.png)

## Download

| System | Always the latest version |
| --- | --- |
| **Windows** 10 / 11, 64-bit (VST3) | **[Theremin53-win64.zip](https://github.com/warspite-ctrl/theremin-53/releases/latest/download/Theremin53-win64.zip)** |
| **Mac**, macOS 10.15 or later, Apple Silicon and Intel (VST3 + AU) | **[Theremin53-mac.zip](https://github.com/warspite-ctrl/theremin-53/releases/latest/download/Theremin53-mac.zip)** |

How to install and use it: [docs/README.txt](docs/README.txt) (English), [docs/LIESMICH.txt](docs/LIESMICH.txt) (Deutsch).
Both are also in the ZIP files. Older versions are on the [Releases](../../releases) page.

The Mac version is built and tested automatically (auval, pluginval) but has not been tried by hand on a Mac yet, and it
is not notarised by Apple; the manual explains the one extra step. [Feedback](../../issues) is welcome.

> **Deutsch:** Kostenloses Theremin als Instrument für die DAW, spielbar mit MIDI-Noten, Automationskurven oder Maus.
> Die beiden Links oben laden immer die neueste Version. Installation und Bedienung stehen in
> [docs/LIESMICH.txt](docs/LIESMICH.txt). Der Quellcode steht unter der GPL-3.0: Jeder darf ihn benutzen, ändern und
> weitergeben, veränderte Versionen müssen aber ebenfalls offen bleiben. Wie man das Plugin baut und mit einer KI
> verändert, steht in [docs/AENDERN.md](docs/AENDERN.md).

## What it does

- Pitch and Volume are two automatable parameters, like the two hands of the player
- MIDI notes glide into each other; pitch bend, modulation wheel and expression work
- 25 presets: classic, sci-fi, vocal, ambient, horror and crime, dark and experiment, two of them made for surf rock
- Snap pulls the pitch into a scale, including the double harmonic "Misirlou" scale
- Tube drive, singing voice body, sub octave, filter, tempo-synced delay, reverb
- A laboratory section: noise, drift, a second transmitter, drone
- On Windows it shows up on the display of a Native Instruments Kontrol S-Series MK3 keyboard, with knobs, 4D encoder and key lights
- Save your own sounds; hints in English and German; resizable window

![The preset list](docs/screenshot-presets.png)

## Building

Get the source with its submodule:

```sh
git clone --recursive https://github.com/warspite-ctrl/theremin-53.git
cd theremin-53
```

**macOS** (VST3 + AU; needs CMake and the Xcode command line tools):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build -j 4
```

**Windows version, built on Linux** with the zig compiler, exactly as the published version is made (needs CMake, Ninja
and `pip install ziglang`):

```sh
export ZIG_WRAP="$PWD/cmake/zig"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/windows-zig.cmake
ninja -C build Theremin53-vst3
```

The plugin ends up in `build/bin/`. On macOS and Linux, `build/t53-check` tests the sound engine and `build/t53-render`
turns small text scores into WAV files.

You do not need a computer for either: every push to `main` runs [the build](.github/workflows/build.yml), tests both
versions (engine checks, `pluginval`, on the Mac also `auval`) and keeps the ZIP files with the run.

### Publishing a new version

Raise the number in `src/DistrhoPluginInfo.h`, in the first line of `docs/README.txt` and `docs/LIESMICH.txt`, and add a
section to `CHANGELOG.md`. After the push, the build publishes a new release if all tests pass. The download links stay the same.

## Project layout

| Path | What it is |
| --- | --- |
| `src/ThereminDSP.hpp` | the sound engine |
| `src/Params.hpp`, `src/Presets.hpp` | parameters, scales and the 25 presets |
| `src/Theremin53Plugin.*` | connection to the DAW |
| `src/Theremin53UI.cpp` | the window (NanoVG drawing, mouse and keyboard) |
| `src/UserPresets.hpp`, `src/Tips.hpp` | own sounds, mouse-over hints in English and German |
| `src/Kontrol*` | display, knobs and lights of a Kontrol S-Series MK3 (Windows) |
| `src/UiAssets.hpp`, `src/UiLayout.hpp`, `src/KontrolAssets.hpp` | **generated** artwork and positions, do not edit by hand |
| `design/`, `render/` | Blender scene as Python scripts, fonts, and the rendered pictures |
| `cmake/` | small patches to DPF, and the zig toolchain |
| `tools/` | engine checks, offline renderer, version number |
| `dpf/` | [DISTRHO Plugin Framework](https://github.com/DISTRHO/DPF) (git submodule) |

## Licence

Copyright (C) 2026 Vintage63 and contributors.

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License
as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
It comes without any warranty. See [LICENSE](LICENSE).

Third-party parts keep their own licences: DPF and pugl (ISC), NanoVG (zlib), stb_image (public domain), the fonts Jost and
Molle (SIL OFL 1.1). Details: [docs/THIRD-PARTY-LICENSES.txt](docs/THIRD-PARTY-LICENSES.txt).
