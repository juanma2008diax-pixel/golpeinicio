# PulseArc Architecture

## Module Breakdown

```text
Source/
├── ParameterIDs.h              # Single source of truth for APVTS IDs, modes, and beat divisions
├── PluginProcessor.{h,cpp}     # JUCE AudioProcessor, buses, APVTS, presets, undo, XML/JSON state
├── PluginEditor.{h,cpp}        # Responsive layout, top bar, toolbar, side panels, bottom strip
├── DSP/
│   ├── Smoothing.h             # Sanitizer (NaN/Inf/denormal), dB helpers, soft clip, smoothers
│   ├── Metering.h              # Lock-free atomic peak/GR meters and phase-aligned scope buffer
│   ├── CurveData.{h,cpp}       # Editable curve model, Smooth/Linear/Hold, vertical tension, JSON
│   ├── CurveEngine.{h,cpp}     # Wait-free triple-buffered dual 2048-pt LUT engine + 3ms crossfade
│   ├── SidechainDetector.{h,cpp} # Band-focus pre-filter + dual-envelope transient detector + hold
│   └── VolumeShaper.{h,cpp}    # Real-time clock, sync, trigger fallback, A/R shaping, M/S & L/R
├── Presets/
│   ├── PresetData.{h,cpp}      # Preset struct, JSON serializer, 22 embedded factory presets
│   └── PresetManager.{h,cpp}   # Factory protection + user preset Save/Load/Rename/Delete CRUD
├── Undo/
│   └── UndoHistory.{h,cpp}     # Bounded linear undo/redo history for curve/mode snapshots
└── UI/
    ├── Theme.h                 # Dark charcoal, neon cyan/purple palette, font helpers, logo path
    ├── CustomLookAndFeel.{h,cpp} # Glowing rotary arcs, sleek faders, toggles, combos, popups
    ├── CurveEditor.{h,cpp}     # High-DPI envelope canvas, draw mode, tension diamonds, scope
    ├── MeterComponent.{h,cpp}  # Vertical stereo I/O + GR bars and horizontal sidechain LED meter
    ├── PresetBrowser.{h,cpp}   # Mini-curve thumbnail list & searchable non-modal browser overlay
    └── SettingsPanel.{h,cpp}   # UI scale, waveform/grid options, soft clipper, bus status
```

## Real-Time Thread Safety Guarantees

1. **Zero Allocations on Audio Thread**: Verified by an automated global `operator new` interceptor test across 500 consecutive audio blocks in `Tests/DspUnitTests.cpp`.
2. **Wait-Free Triple-Buffered LUTs**: Curve edits are baked to 2048-point float arrays on the message thread and published into a 3-slot atomic triple-buffer (`CurveEngine::TripleLut`). The audio thread never acquires locks or allocates memory; swapping to a newly published curve applies a ~3 ms linear crossfade to eliminate clicks.
3. **Click-Free Parameter & Mode Transitions**: `Mix`, `Depth`, `Output Gain`, `Timing Shift`, `Stereo Offset`, and `Bypass` run through per-sample one-pole smoothers. Envelope gain slopes pass through an asymmetric attack/release ballistic smoother.
4. **Denormal & NaN Protection**: `juce::ScopedNoDenormals` is enabled at `processBlock` entry, and every input, detector, and output sample passes through `sanitizeSample()`.
5. **Lock-Free Telemetry**: Meters and the 256-bin phase-aligned dry/wet waveform scope communicate exclusively via relaxed atomics.
6. **Non-Modal UI**: `JUCE_MODAL_LOOPS_PERMITTED=0` prevents DAW message-loop deadlocks inside VST3 hosts like FL Studio 25.

## State Persistence & Compatibility

- VST3 chunk state stores `<PulseArcState>` XML containing the complete APVTS parameter ValueTree, serialized JSON for both `curveA` and `curveB`, active preset metadata, and UI preferences (`uiScale`, `showWaveform`, `showGrid`, `snapX`, `snapY`, `gridSubdiv`).
- Preset files use portable UTF-8 JSON with the `.pulsearc` extension.
