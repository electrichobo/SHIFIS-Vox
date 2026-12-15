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

## Open verification

Check installed vMix 29 and Resolve 21.2 first. Use a build of OBS with native VST3 for the OBS test. The installed OBS version is 32.2.1. Exercise mono and stereo, offline rendering, preset and session recall, keyboard navigation, and scaling. Schedule the first level-matched speech pass with clean, noisy, and reverberant recordings.

The core's de-reverb reduces late tails between phrases. Its effectiveness on speech in different rooms still needs listening tests. Sample limiting and integrated loudness estimation have their current scope marked in the README. Leave release licensing and signing open until the owner makes the distribution decision.
