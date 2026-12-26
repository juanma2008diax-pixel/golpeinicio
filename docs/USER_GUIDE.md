# PulseArc User Guide

**PulseArc** by **AetherDSP** is a zero-latency rhythmic volume shaper, sidechain ducker, and creative envelope modulator.

## Interface Overview

1. **Top Bar**
   - **Logo & Branding**: Clickable workspace identity.
   - **Preset Pill (`<` / Name / `>` / `SAVE`)**: Cycle presets quickly, open the full searchable/categorized **Preset Browser**, or save your custom shape.
   - **Undo / Redo**: Full bounded history stack (`Ctrl/Cmd+Z`, `Ctrl/Cmd+Shift+Z`, or `Ctrl/Cmd+Y`).
   - **Bypass**: Click-free soft bypass crossfading smoothly between wet and dry audio.
   - **Settings**: UI scale (`75%`–`150%`), waveform scope toggle, grid toggle, optional safety soft clipper, and live sidechain bus indicator.

2. **Curve Editor (Center)**
   - **Double-click empty canvas**: Add a new control point.
   - **Drag point**: Move vertically (gain) and horizontally (beat position). Hold `Shift` for precision micro-adjustment.
   - **Double-click interior point** or press `Delete`/`Backspace`: Remove point.
   - **Drag diamond handle (`◇`) vertically**: Bend segment tension smoothly upward or downward. Double-click diamond to reset tension.
   - **Right-click menu**: Switch segment interpolation (`Smooth`, `Linear`, `Hold`), reset tension, delete node, flip vertically, mirror horizontally, or reset flat/default.
   - **Draw Mode (`DRAW`)**: Paint custom envelopes freehand directly onto the timeline; strokes auto-simplify into clean editable points.
   - **Snap X / Snap Y & Grid**: Align nodes to `1/4`, `1/8`, `1/16`, or `1/32` subdivisions.
   - **Loop Link (`LOOP`)**: Keep start (`0.0`) and end (`1.0`) gain points locked together vertically for seamless loops.
   - **Channel Tabs (`L / M` & `R / S`)**: Active in `Dual L / R` and `Mid / Side` modes to edit each channel independently while seeing the opposite channel ghosted behind it.
   - **Live Waveform Scope**: Displays the incoming dry waveform behind the curve and the ducked neon output waveform aligned to cycle phase.

3. **Right Side Panel**
   - **Curve Presets**: Scrollable thumbnail bank showing all 22 factory presets plus your saved user presets.
   - **Trigger & Sidechain**:
     - **Sync Mode**: `Host Sync` (DAW PPQ locked), `Free Run` (internal BPM clock), or `Audio Trigger` (external sidechain transient trigger).
     - **Filter**: `Full Band`, `Low Kick (<190Hz)`, or `High Snap`.
     - **Thresh / Sens / Hold / Release**: Dial in exact transient locking with the live amber threshold meter and emerald trigger LED.
     - **Fallback**: Automatically falls back to internal tempo sync whenever no external kick triggers arrive.
     - **1-Shot**: Runs one curve cycle per trigger and holds at `y(1.0)` until the next hit (disable for retrigger-loop behavior).
     - **SC Listen**: Auditions the filtered external sidechain signal.
   - **Stereo Routing**:
     - **Stereo Linked**: Identical gain shaping on L and R.
     - **Dual L / R**: Independent Left and Right curves with optional phase **Offset** (`-50%` to `+50%`) for alternating stereo pumps.
     - **Mid / Side**: Independent shaping on Mid (`0.5*(L+R)`) and Side (`0.5*(L-R)`) for carving center kick headroom while keeping stereo ambience wide.

4. **Bottom Control Strip**
   - **BPM / Sync Card**: Live synced tempo indicator (`HOST SYNC`, `EXT TRIG`, or `FREE RUN`), editable BPM readout, **Beat Division** selector (`1/1` through `1/32`, including triplets), **Timing** phase shift knob (`-50%` to `+50%`), and **Retrig** button.
   - **Hero Knobs**: `MIX` (dry/wet), `DEPTH` (modulation intensity), `ATTACK` (downward duck smoothing), `RELEASE` (upward recovery smoothing), and `OUTPUT` (`-24 dB` to `+12 dB`).
   - **Level / GR Meters**: Stereo input peak meters, top-down purple gain-reduction bar, stereo output peak meters with peak hold and clip LEDs.
