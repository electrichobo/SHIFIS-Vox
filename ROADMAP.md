# Roadmap

## 1. Windows alpha

- [x] Research VST3 host support and document the intended order and starting values.
- [x] Build a mono and linked-stereo chain with all requested stages and a native control-room editor.
- [x] Add stage presets, full presets, factory profiles, and DAW state recall to the code.
- [x] Add repeatable DSP checks and a timing probe.
- [ ] Verify scanning, editor behavior, recall, and rendering on each target host.

## 2. Tune the voice

1. Build a permissioned speech set with low and high voices, quiet speech, sibilance, laptop and close mics, and clean and noisy rooms.
2. Compare loudness-matched dry and wet takes. Rank intelligibility, low-end weight, consonant damage, and audible pumping.
3. Tune clean, live, and room presets. Compare pre/post placement for deplosive and de-essing when the same recordings reveal a repeatable difference.
4. Run multiple instances with the editor open and closed. Record callback times and round-trip monitoring latency at 44.1, 48, and 96 kHz.

## 3. Prepare a release

- Validate BS.1770 readings against published reference vectors. Measure inter-sample peaks. Evaluate an optional lookahead true-peak mode against an explicit latency budget.
- Evaluate a short, user-triggered gain check, a loudness-matched comparison, and a difference monitor for restoration. Introduce each when it helps listeners tune a real recording.
- Check keyboard and screen-reader workflows in each host, and verify high-DPI layouts and preset errors.
- Decide the distribution license and installer/signing path before publishing binaries.
