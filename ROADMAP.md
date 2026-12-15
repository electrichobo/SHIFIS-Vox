# Roadmap

## 1. Windows alpha

- [x] Research VST3 host support and document the intended order and starting values.
- [x] Build a mono and linked-stereo chain with all requested stages and a native control-room editor.
- [x] Add stage presets, full presets, factory profiles, and DAW state recall to the code.
- [x] Add repeatable DSP checks and a timing probe.
- [x] Verify native OBS scan, editor, stereo recording, and cross-version scene recall. [Results](VALIDATION.md#obs-studio-3310-beta1)
- [ ] Verify live mic and mono in OBS. Check scanning, editor behavior, recall, and rendering in vMix and Resolve.

## 2. Tune the voice

1. Extend the ten existing fixtures to include conversational speech and field recordings with laptop mics and untreated rooms.
2. Run the prepared blind playback comparisons with human listeners. Score intelligibility, low-end weight, consonant damage, and pumping.
3. Revisit the measured 0.1.1 preset choices with listening results. Compare stage placement when the same recordings reveal a repeatable issue.
4. Run multiple instances with the editor open and closed. Record callback times and round-trip monitoring latency at 44.1, 48, and 96 kHz.

## 3. Prepare a release

- Validate BS.1770 readings against published reference vectors. Measure inter-sample peaks. Evaluate an optional lookahead true-peak mode against an explicit latency budget.
- Evaluate a short, user-triggered gain check, a loudness-matched comparison, and a difference monitor for restoration. Introduce each when it helps listeners tune a real recording.
- Check keyboard and screen-reader workflows in each host, and verify high-DPI layouts and preset errors.
- Decide the distribution license and installer/signing path before publishing binaries.
