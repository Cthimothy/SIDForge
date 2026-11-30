# SIDForge

![SIDForge screenshot](docs/screenshot.png)

A Commodore 64 SID chip instrument for Bitwig Studio (and any other DAW), built for Windows 11.
Runs as a **VST3**, a **CLAP** plugin, or a **standalone app**.

The sound comes from **reSID**, the cycle-accurate emulation of the MOS 6581 and 8580 SID chips,
so the oscillators, envelopes and that famous filter behave like the real hardware.

## Using it

1. Pick a sound from the preset list at the top (or use `<` `>`).
2. Tweak it:
   - **Oscillator**: choose waveforms (TRI / SAW / PULSE / NOISE), pulse width, tuning, glide.
   - **Envelope**: the real SID ADSR, 0–15 per stage (the times are shown under each knob).
   - **Filter**: turn it on, pick a mode, set cutoff/resonance. **Sweep** gives each note a filter "pluck".
   - **Modulation**: PWM (the classic moving C64 lead sound) and vibrato. Your mod wheel adds vibrato too.
   - **Arpeggio**: one key plays a fast chord, the classic C64 way. "Held keys" arpeggiates what you hold (Mono mode).
   - **Wave table**: each note steps through up to 8 waveform + pitch steps. This is how C64 drums are made.
     Set **STEPS** above 0 to switch it on.
3. **SAVE** / **LOAD** store sounds as `.sidpatch` files in `Documents\SIDForge Patches`.
   Bitwig's own preset saving works too.

**Mode**: *Mono* plays one note at a time on one SID voice, with glide, like most C64 music.
*Poly* lets you play chords. Each SID chip has 3 voices, so 6/9/12 voices use 2/3/4 emulated chips.

**Tick rate**: arps, wave tables, PWM and vibrato update at this rate, just like a C64 music player.
50 Hz is the authentic PAL speed. Higher rates give smoother, faster effects.

## Building

Requirements: Visual Studio 2022 Build Tools (C++ workload), CMake 3.22+, Git.

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target SIDForge_VST3 SIDForge_CLAP SIDForge_Standalone
```

Outputs (in `build\SIDForge_artefacts\Release\`):
- `VST3\SIDForge.vst3` → copy to `C:\Program Files\Common Files\VST3\`
- `CLAP\SIDForge.clap` → copy to `C:\Program Files\Common Files\CLAP\`
- `Standalone\SIDForge.exe`

Or just run `install.ps1` from an administrator PowerShell after building.

Offline test: `cmake --build build --config Release --target SIDForgeRender`, then run
`build\SIDForgeRender_artefacts\Release\SIDForgeRender.exe renders` to render every preset to WAV.

## License

SIDForge is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License, version 3 (see [LICENSE](LICENSE)). It comes with no warranty.

Copyright (C) 2026 Cthimothy. It uses reSID (GPL v2 or later), JUCE (AGPL v3) and clap-juce-extensions (MIT).
Fine for personal use and open-source sharing; not for closed-source sale.
