# TLM Signature Keys

A **free** R&B keys plugin by TLM (Thawng Ling Music) — made in Myanmar, for
musicians who cannot afford expensive plugins. Not for sale, ever.

FM electric pianos, pads, strings and smooth leads for R&B / soul / hip-hop,
with a built-in chord indicator, a Komplete-style blue light guide above a
live playable keyboard, a second analog pad layer, and a dedicated FX page
(Chorus / Tremolo / Delay / Reverb).

## What's inside

- **FM engine: Dexed, taken as-is** (GPL-3.0) — the authentic DX7-class sound,
  including its engine modes and DX7/Dexed `.syx` cartridge compatibility.
  Only `PluginProcessor` carries small, clearly-marked TLM patches (editor
  hook, stereo FX insert, Layer B MIDI tap, Attack/Release macros).
- **32 original factory presets** (Keys / Pads / Strings / Leads), generated
  by `tools/make_factory_bank.py` and embedded as the startup cartridge.
- **Original TLM code** (`source/tlm/`): the approved TLM UI, chord detector,
  light guide, analog pad layer (Layer B) and the stereo FX chain.
- JUCE framework; MTS-ESP client (MIT); msfa FM engine (Apache-2.0).

## Build (macOS, via GitHub Actions)

1. Push this repo to GitHub.
2. The **Build macOS** workflow runs automatically (or start it manually
   from the Actions tab).
3. Download the `TLM-Signature-Keys-macOS` artifact from the run.
4. Install:
   - `TLM Signature Keys.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `TLM Signature Keys.component` → `~/Library/Audio/Plug-Ins/Components/`
   - The Standalone app can be opened directly for a quick test.
5. Rescan plugins in your DAW (tested with Fender Studio Pro).

Local build: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`
(JUCE, MTS-ESP and tuning-library are fetched automatically at the exact
commits upstream Dexed pins.)

## Licence

GPL-3.0 — see `LICENSE` and `CREDITS.md`. Because the plugin is GPL, its
complete source is published right here, as the licence requires.
