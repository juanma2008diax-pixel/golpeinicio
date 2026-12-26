# Installing PulseArc VST3 in FL Studio 25 (Windows 10/11 64-bit)

## 1. Install the VST3 Bundle

Copy the compiled **`PulseArc.vst3`** folder (the entire `.vst3` directory bundle, not just the inner `.vst3` binary) into the standard Windows VST3 directory:

```text
C:\Program Files\Common Files\VST3\PulseArc.vst3
```

You may be prompted for Windows Administrator permission when copying into `Program Files`.

## 2. Optional Standalone Application

`PulseArc.exe` can be placed in any convenient folder (for example, `C:\Program Files\AetherDSP\PulseArc\PulseArc.exe`) to test curves and audio input without opening a DAW.

## 3. Scan & Load in FL Studio 25

1. Open **FL Studio 25**.
2. Go to **Options -> Manage plugins**.
3. Ensure **`C:\Program Files\Common Files\VST3`** is listed under **Plugin search paths**.
4. Click **Find installed plugins**.
5. Locate **PulseArc** (Manufacturer: **AetherDSP**, Category: **Fx / Dynamics / Tools**).
6. Star (favorite) it to show it inside the Mixer FX slot picker.
7. Add **PulseArc** to any Mixer insert track (for example, Bass, Synths, Pads, or Vocal bus).

## 4. Routing External Sidechain Audio (Optional) in FL Studio 25

PulseArc works immediately without external routing using **Host Sync** (locked to FL Studio's tempo and playback position). To trigger curves from a real kick drum:

1. Select your **Kick** mixer track in FL Studio.
2. Right-click the send arrow at the bottom of your target track (e.g., Bass track) and select **Sidechain to this track**.
3. Open **PulseArc** on the Bass track and click the **gear icon (Detailed settings)** at the top-left of the FL Studio Plugin Wrapper.
4. Go to the **Processing** tab -> **Connections** -> **Stereo Aux In** (`Sidechain`).
5. Right-click the input selector and choose your **Kick** track (or set index `1`).
6. Inside PulseArc's right-side **Trigger & Sidechain** panel:
   - Set Sync Mode to **Audio Trigger**.
   - Keep **Filter** on `Low Kick (<190Hz)` to isolate kick fundamentals from hats/snares.
   - Adjust **Thresh** until the amber line sits cleanly below your kick peaks and the **emerald LED** flashes once per kick.
   - Toggle **SC Listen** briefly if you want to audition the filtered trigger signal.
   - Leave **Fallback** ON if you want seamless host-synced pumping during kick-less breakdowns.

## 5. User Preset Directory

User-saved `.pulsearc` presets are stored at:

```text
%APPDATA%\AetherDSP\PulseArc\Presets\
```

On Linux:

```text
~/.config/AetherDSP/PulseArc/Presets/
```

## 6. Verification Checklist in FL Studio 25

Since automated CI cannot launch a proprietary FL Studio GUI session, please run this quick manual smoke test on Windows after copying `PulseArc.vst3`:

- [ ] Plugin loads cleanly with zero Wrapper warnings or crashes.
- [ ] Play/Stop/Loop jumps in the FL Studio Playlist keep the curve playhead locked to beat divisions (`1/4`, `1/8`, triplets).
- [ ] Automating **Mix**, **Depth**, **Attack**, **Release**, **Output Gain**, **Trigger Threshold**, and **Curve Preset** records and plays back smoothly without clicks.
- [ ] Saving and reopening an `.flp` project restores both parameters and custom drawn curves identically.
- [ ] External sidechain routing triggers reliably when a kick track is sidechained to the Mixer Aux In.
- [ ] Resizing and switching UI scale (`75%–150%`) stays crisp on standard and HiDPI displays.
