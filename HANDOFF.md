# Handoff

## Reproduce the build

1. Open [README](README.md#build-and-load) for the Windows build commands.
2. Run `ctest --test-dir build-dsp -C Release --output-on-failure` after configuring `build-dsp` with `-DSHIFIS_BUILD_PLUGIN=OFF`.
3. Open the built VST3 in a host that supports it. Verify editor operation and state recall before using it on a live production.

## Start in these files

| File | Role |
| --- | --- |
| `src/VoiceChain.cpp` | Fixed signal order, bypass ramps, dynamics, and K-weighted loudness |
| `src/Restoration.cpp` | Causal impulse, low-band burst, stationary noise, and late-tail attenuation |
| `src/Plugin.cpp` | Host parameters, stage and chain preset data, factory profiles, and state recall |
| `src/Console.cpp` | In-host editor, peak readout, and editable EQ |
| `tests/VoiceChainTests.cpp` | DSP regressions and optional benchmark |

## Windows alpha verification

- Release build and both CTest suites passed. The editor checks exercised all 15 stage toggles, the global bypass, four factory selections, keyboard slider changes, ten EQ-band selectors, shape and gain changes, and host, stage, and chain preset round trips. The native save and open dialogs still need a manual host pass.
- Tracktion pluginval 1.0.4 passed at strictness 8. It scanned the VST3, opened its editor during audio, exercised automation and state recall, and confirmed zero reported samples of latency. It processed 44.1, 48, and 96 kHz at block sizes from 64 to 1,024 samples.
- Input and tonal EQ screenshots at the 745 × 540 minimum fit their controls and status line. Calculated default text contrast was at least 7.89:1 for the main labels and button text. The base rotary edge on its cap measured 3.53:1. Screen-reader behavior depends on the host and remains open.
- The Release DSP benchmark processed 20 seconds of synthetic stereo at 48 kHz with 128-frame blocks in about 36 ms with defaults and 246 ms with every stage and all ten EQ bands active. These timings exclude the host, editor, and device driver.

## 0.1.1 milestone

- The [validation report](VALIDATION.md) records ten real-speech fixtures, the level-matching method, measured preset changes, and the portable OBS test. The installed OBS 32.2.1 is older than the build used for this test.
- The local plugin archive is `build-release/SHIFIS-Vox-0.1.1-Windows-x64.zip`. The randomized WAV pack is `build-speech/SHIFIS-Vox-blind-AB.zip`. The separate scoring key is `build-speech/blind-ab-key.json`.
- Use `tests/match_speech.py` and the Release `shifis_plugin_tests` executable to render new speech clips or compare parameter variants.

## 0.1.2 feature pass

- Input now offers a five-second peak check and a user-applied trim suggestion near -6 dBFS. Clipped or very quiet input produces no suggestion. The check holds only a peak value in memory and records no audio.
- Expander attack and release, dehum harmonic count, and limiter release are now host parameters. They are appended after the 0.1.1 parameter range, so existing parameter IDs and indices remain in place.
- Preset format version two requires a complete, ordered set of records. Version-one host, chain, and stage data can load with default values for the added controls. Tests cover the legacy stage migration and rejection of a missing complete record.
- The 0.1.1 randomized playback pack is held for the later bulk listening pass. No new listening preference was inferred from this feature work.
- The 0.1.2 Release build, both CTest suites, and pluginval 1.0.4 at strictness 8 passed. The local archive is `build-release/SHIFIS-Vox-0.1.2-Windows-x64.zip`. The VST3 binary SHA-256 is `22068ee36a2856251b956e4ad94966de73dd3bd6239433b4c7b1eba6c161b6c3`.
- The exact 0.1.2 bundle initialized and recorded in the isolated portable OBS 33.1.0-beta1 profile. Dry and filtered stereo AAC tracks decoded. Five speech windows were 12.71 to 12.87 dB apart with the scene's -12.6 dB input trim. The hidden-window run did not inspect editor controls.

## Open verification

Verify 0.1.2 editor interaction and live mic/mono in OBS, then verify vMix 29 and Resolve 21.2 separately, including mono and stereo layout, editor scaling, automation, and saved-state recall. Measure actual OBS monitoring and A/V sync with a shared timestamped source. Run the bulk blind listening pass only after the feature and host checks are complete.

The core's de-reverb reduces late tails between phrases. Its effectiveness in different rooms still needs listening tests. Sample limiting and integrated loudness estimation have their current scope marked in the README. Leave release licensing and signing open until the owner makes the distribution decision.
