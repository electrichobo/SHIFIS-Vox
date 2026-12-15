# Roadmap

## 1. Windows alpha

- [x] Research VST3 host support and document the intended order and starting values.
- [x] Build a mono and linked-stereo chain with all requested stages and a native control-room editor.
- [x] Add stage presets, full presets, factory profiles, and DAW state recall to the code.
- [x] Add repeatable DSP checks and a timing probe.
- [x] Verify native OBS scan, editor, stereo recording, and cross-version scene recall. [Results](VALIDATION.md#obs-studio-3310-beta1)
- [x] Add a five-second input gain check, expander timing, dehum harmonic count, limiter release, and versioned preset migration.
- [x] Scan and record with the 0.1.2 bundle in the isolated OBS 33.1 portable profile.
- [ ] Verify live mic and mono in OBS. Check editor interaction with 0.1.2, and scan, recall, and render in vMix and Resolve.

## 2. Bulk listening pass

Start this section after the feature set and host checks above are complete. The 0.1.1 randomized playback pack is exploratory material and is held until then.

1. Add conversational speech and field recordings from laptop mics and untreated rooms to the ten existing fixtures.
2. Render dry and all four factory profiles in one batch, match playback loudness, and randomize identities.
3. Have human listeners score intelligibility, low-end weight, consonant damage, pumping, and preference on identical passages.
4. Change presets only for repeatable listening findings, then rerender the full batch.
5. Run multiple instances with the editor open and closed. Record callback times and round-trip monitoring latency at 44.1, 48, and 96 kHz.

## 3. Prepare a release

- Validate BS.1770 readings against published reference vectors. Measure inter-sample peaks. Evaluate an optional lookahead true-peak mode against an explicit latency budget.
- Evaluate a loudness-matched comparison and a difference monitor for restoration after the bulk pass shows a need for either control.
- Check keyboard and screen-reader workflows in each host, and verify high-DPI layouts and preset errors.
- Decide the distribution license and installer/signing path before publishing binaries.
