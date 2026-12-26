# PulseArc — Rhythmic Volume Shaper (VST3 / Standalone)

**PulseArc** by **AetherDSP** is a modern, zero-latency rhythmic volume shaper and sidechain ducking plugin built with **C++20**, **JUCE 8 (`8.0.18-security`)**, and **CMake**, engineered for **Windows 10/11 (64-bit, Visual Studio 2022 MSVC, FL Studio 25)** and **Linux (GCC/Ninja)**.

Inspired by the fast workflow of classic rhythmic duckers while featuring an original codebase, architecture, visual identity, and DSP engine.

## Key Features

- **Interactive Custom Curve Editor**
  - Double-click to add/remove points, drag horizontally & vertically, Shift for fine precision
  - **Smooth**, **Linear**, and **Hold/Step** segment interpolation
  - Draggable midpoint **tension handles (`◇`)** with symmetric vertical curve bending
  - Freehand **Draw Mode** with automatic node simplification
  - Grid snapping (`1/4`, `1/8`, `1/16`, `1/32`), **Loop Link**, Flip, Mirror, Copy A→B, Reset Flat
  - Live **phase-aligned dry/wet waveform scope** and animated playhead spark trail
  - Real-time curve edits without restarting playback (wait-free triple-buffered 2048-pt LUTs + 3 ms crossfade)
- **Sidechain / Ducking Engine**
  - Automatic DAW BPM & PPQ tempo sync across **11 beat divisions**: `1/1`, `1/2`, `1/2 T`, `1/4`, `1/4 T`, `1/8`, `1/8 T`, `1/16`, `1/16 T`, `1/32`, `1/32 T`
  - **Host Sync**, **Free Run**, and **Audio Trigger** modes
  - **Mix** (0–100%), **Depth** (0–100%), **Attack** (0.1–150 ms), **Release** (1–500 ms), **Timing Shift** (-50% to +50%), **Retrigger**
- **External Sidechain Audio Trigger**
  - Optional VST3 auxiliary stereo/mono input bus (`Sidechain`)
  - Band-focus pre-filter (`Full Band`, `Low Kick <190Hz`, `High Snap`)
  - Adjustable **Threshold**, **Sensitivity**, **Hold**, **Release**, **1-Shot / Retrigger**, **SC Listen**, and automatic **Internal Fallback**
- **Stereo & Advanced DSP**
  - Mono and Stereo support
  - **Stereo Linked**, **Dual L/R** (independent curves + phase offset), and **Mid/Side** routing
  - Click-free smoothed parameters, soft bypass, optional safety soft clipper, NaN/Inf/denormal protection
  - Lock-free stereo **IN / GR / OUT** peak meters with peak hold and clip LEDs
- **22 Factory Presets + Full User Preset CRUD**
  - Includes *Classic Sidechain, Deep Pump, Gentle Duck, Hard Pump, Trap Bounce, Reggaeton Bounce, Hyperpop Pump, EDM Sidechain, Vocal Duck, Smooth Pads, Fast Release, Long Release, Half-Time Pump, Quarter Note Pump, Ghost Kick, Sub Bass Control, Rhythmic Gate, Creative Movement, Reverse Pump, Custom Curve, Stereo Ping-Pong,* and *Mid Focus Duck*.
  - Save, Load, Rename, and Delete user `.pulsearc` JSON presets with mini-curve thumbnails and instant search/category filtering.
- **Full DAW Automation & State Persistence**
  - All core parameters (Mix, Depth, Attack, Release, Output Gain, Timing, BPM, Sync Mode, Division, Curve Preset, Stereo Mode/Offset, Sidechain Threshold/Sensitivity/Hold/Release/Filter, Retrigger, Bypass, Soft Clip) exposed via JUCE APVTS.
  - Project state persists APVTS parameters, custom L/R curves, and UI preferences.

## Building on Windows (Visual Studio 2022 / MSVC)

### Prerequisites
- Windows 10/11 64-bit
- Visual Studio 2022 with **Desktop development with C++**
- CMake 3.22+
- Git (CMake automatically fetches JUCE `8.0.18-security` unless `-DJUCE_SOURCE_DIR` is provided)

### Build Commands

```powershell
# Configure (Visual Studio 2022 x64)
cmake --preset windows-msvc-release

# Compile VST3, Standalone, Unit Tests, and Host Validator
cmake --build --preset windows-msvc-release --parallel

# Run Automated DSP & Processor Tests
ctest --preset windows-msvc-release

# Validate the compiled VST3 binary
.\build\win-x64\PulseArcVst3HostTest_artefacts\Release\PulseArcVst3HostTest.exe `
  .\build\win-x64\PulseArc_artefacts\Release\VST3\PulseArc.vst3
```

Compiled outputs:
- **VST3 bundle**: `build\win-x64\PulseArc_artefacts\Release\VST3\PulseArc.vst3`
- **Standalone app**: `build\win-x64\PulseArc_artefacts\Release\Standalone\PulseArc.exe`

Copy `PulseArc.vst3` to:

```text
C:\Program Files\Common Files\VST3\
```

See [docs/INSTALL_FL_STUDIO.md](docs/INSTALL_FL_STUDIO.md) for FL Studio 25 setup and sidechain routing instructions.

## Building on Linux (Ubuntu 24.04)

```bash
sudo apt-get install -y libasound2-dev libjack-jackd2-dev ladspa-sdk \
  libcurl4-openssl-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev \
  libglu1-mesa-dev xvfb ninja-build pkg-config

cmake --preset linux-ninja-release
cmake --build --preset linux-ninja-release --parallel
ctest --preset linux-ninja-release
```

## CI / Automated Windows MSVC Builds

The repository includes [`.github/workflows/build.yml`](.github/workflows/build.yml), which compiles, runs unit tests, validates the compiled VST3 binary, and uploads downloadable artifacts on both:
- **`windows-2022`** (MSVC 2022 x64 `PulseArc.vst3` + `PulseArc.exe`)
- **`ubuntu-24.04`** (GCC/Ninja x64 `PulseArc.vst3` + `PulseArc`)

## Interface Previews

| Classic Sidechain (Default View) | Mid / Side Mode (Dual Curves) |
| :---: | :---: |
| ![PulseArc Classic Sidechain](docs/ui_main.png) | ![PulseArc Mid/Side Mode](docs/ui_mid_side.png) |

![PulseArc Preset Browser](docs/ui_presets.png)

## Documentation

- [Installation & FL Studio 25 Guide](docs/INSTALL_FL_STUDIO.md)
- [User Guide](docs/USER_GUIDE.md)
- [Architecture & Real-Time Safety](docs/ARCHITECTURE.md)

## License & Originality

All source code, UI layout, vector logo artwork, preset curves, and branding in this project are original work created for **PulseArc / AetherDSP**. No copyrighted assets or proprietary source code are copied from third-party plugins.
