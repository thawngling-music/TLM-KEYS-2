# Credits

**TLM Signature Keys** — designed and built by TLM (Thawng Ling Music), Myanmar.
Factory presets, UI design, chord indicator, light guide, Layer B pad synth,
FX chain and the V0.3 analog character stage (`source/tlm/TlmAnalog.h` —
oversampled tape-style saturation, RBJ-cookbook EQ voicing, soft-knee peak
catcher, all from standard published DSP techniques) are original TLM work,
released under GPL-3.0.

## Third-party components

- **Dexed** — FM synthesis engine and plugin core, by Pascal Gauthier /
  Digital Suburban. GPL-3.0. https://github.com/asb2m10/dexed
  Used as-is (small TLM patches in `source/PluginProcessor.*`, each marked
  with a `TLM` comment).
- **msfa** (Music Synthesizer for Android FM engine) — Apache-2.0.
  (c) 2012 Google Inc. and the msfa authors. In `source/msfa/`.
- **JUCE** — application/plugin framework. GPL-3.0 / commercial dual licence.
  https://juce.com
- **MTS-ESP client** — micro-tuning support, (c) ODDSound, MIT licence.
  https://github.com/ODDSound/MTS-ESP
- **tuning-library** — (c) Surge Synth Team, MIT licence.
  https://github.com/surge-synthesizer/tuning-library

"Dexed", "DX7" and "Yamaha" are names/trademarks of their respective owners;
they are used here only to describe compatibility. This plugin is not
affiliated with or endorsed by Yamaha or Digital Suburban.
