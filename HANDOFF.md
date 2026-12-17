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

- Release build and both CTest suites passed. The editor checks exercised all 15 stage toggles, the global bypass, four factory selections, keyboard slider changes, ten EQ-band selectors, shape and gain changes, and host, stage, and chain preset round trips. Native stage and chain save/open dialogs passed in vMix 29.
- Tracktion pluginval 1.0.4 passed at strictness 8. It scanned the VST3, opened its editor during audio, exercised automation and state recall, and confirmed zero reported samples of latency. It processed 44.1, 48, and 96 kHz at block sizes from 64 to 1,024 samples.
- The earlier 0.1.3 dropdown editor fit at 745 × 540. The current source replaces it with a 15-link signal path and a 900 × 700 minimum; local Input and Tonal EQ snapshots fit. Host resizing, keyboard focus, and screen-reader behavior for this layout remain open. The prior calculated contrast results apply to the shared palette, not a new host inspection.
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

The current source has an always-visible, numbered 15-link path. A Resolve host check found that Tonal EQ kept the previous stage heading. `src/Console.cpp` now draws the Tonal EQ heading and places its one-line help above the graph. The Release build, both CTest suites, and pluginval 1.0.4 at strictness 8 passed. The rebuilt VST3 binary SHA-256 is `983f50a06fcdc12ba65b7dd5d84e6678ae2e471f781fc0357c6dba01b71a1a28`. The old `SHIFIS-Vox-0.1.3-Windows-x64.zip` still has the dropdown editor. For private testing, use ignored `build-release/SHIFIS-Vox-0.1.3-current-editor-INTERNAL-Windows-x64.zip`; its packed binary hash matches the host-tested build. Public package review remains open.

Resolve 21.2's available-plugin list reported SHIFIS Vox loaded successfully even though the Fairlight Effects search for `SHIFIS` was empty. From the existing scratch comparison project, Audio 1 / Slot 1 opened the rebuilt editor with the saved -12.0 dB trim. The corrected Tonal EQ heading and global Paused versus local Bypassed labels were visible. An attempted resize did not change the editor dimensions, so host resizing remains open. Resolve was closed without saving the scratch edit; its original three scan paths remained in place.

Portable OBS 33.1.0-beta1 used the `SHIFIS Vox 013 mono` scratch scene and profile. Its startup log recorded successful VST3 initialization and a GUI. The filter selector displayed SHIFIS-Vox, and the rebuilt editor opened at 902 × 731 pixels with moving peak meters, all 15 links, Tonal EQ, and the recalled -12.0 dB trim. A 25.28-second recording saved separate dry and processed AAC tracks. Five aligned speech windows differed by -12.06 to -12.48 dB; the independently started Media Sources had a 77.5 ms coarse offset, which is not plugin latency. The temporary system VST3 copy was removed after both hosts closed. Full keyboard, resize, preset-dialog, and host recall workflows remain open. See [Validation](VALIDATION.md#always-visible-signal-path-editor).

vMix 29.0.0.49 found the rebuilt VST3 with SHA-256 `983f50a06fcdc12ba65b7dd5d84e6678ae2e471f781fc0357c6dba01b71a1a28`. The first scratch production reopened with its enabled Master insert and -12 dB trim; its mono speech capture measured a 12.09 dB RMS drop against host bypass. The extended scratch production added distinct speech to each stereo channel. With -12 dB trim, Master processing lowered RMS by 12.09 dB left and 12.04 dB right; an input insert with Master bypassed lowered it by 12.08 and 12.03 dB. Both voices stayed separate. Native stage and chain file dialogs preserved their scopes; changing trim live from -12 to -6 dB raised each recorded channel by exactly 6.00 dB. Master and input on/off shortcuts passed. The extended scratch production reopened with the Master insert enabled, -12 dB trim, and 75 Hz high-pass cutoff. Its temporary input insert was removed; the original recording path and WAV option were restored; vMix was closed; and the temporary system VST3 copy was removed. vMix 29 offers no documented per-parameter automation path, so timed automation remains unverified. See [Validation](VALIDATION.md#vmix-29-extended-stereo-and-preset-checks).

The 0.1.3 candidate adds low, middle, and high register starts at 60, 75, and 90 Hz. Its 40-render sample probe, both CTest suites, and pluginval strictness 8 passed. The limiter-enable transition now respects the sample ceiling. The local archive is `build-release/SHIFIS-Vox-0.1.3-Windows-x64.zip`; VST3 SHA-256 is `7a6bbf3941967dae82b8e1531cc782777b526803ed0739e3f0a97f99bd998be5`. See [Validation](VALIDATION.md#013-sample-gate). The candidate has not had human preference scoring.

Resolve 21.2 Studio discovered and inserted the exact 0.1.3 VST3 in a new scratch project, opened its editor, played a speech fixture, exported non-silent stereo PCM, and recalled the insert after reopening the project. Its original VST scan paths were restored. A separate scratch copy rendered enabled and bypassed exports from a stereo track carrying a mono fixture, a true 1.0 mono track, and a 2.0 track carrying distinct left and right speech. With -12 dB trim, six speech windows on the stereo source differed by 12.03 to 12.30 dB per channel. The processed channels remained distinct. See [Resolve validation](VALIDATION.md#resolve-212-studio-scratch-test).
The first Fairlight parameter-automation gesture was inconclusive: the trim control reached +24 dB, but a time-varying lane or render was not confirmed. The unsaved edit was discarded, and reopening the scratch copy restored -12 dB. Keep the automation gate open. See [Resolve validation](VALIDATION.md#resolve-212-studio-scratch-test).

A backup of the original scratch project is in ignored `build-resolve/shifis_host_qa_before_comparison.drp`. The comparison project is `SHIFIS-Vox Resolve Compare 2026-12-15`; the original scratch project was not edited.

The 0.1.3 VST3 passed an isolated portable OBS 33.1.0-beta1 retry: scan, native editor, moving meters, input-trim adjustment, and separate dry and processed recordings of a mono speech fixture. Five initial speech windows showed a 12.05 to 12.23 dB processed level drop with -12.0 dB trim. A second capture made immediately after restart, without opening the filter, confirmed saved-state audio recall: four active speech windows were 12.05 to 12.25 dB below dry. The first retry capture had an empty VST3 selector and no audio change, so it is excluded. The selector still displayed empty after a long scan even though OBS's startup log initialized the saved plug-in; manual reselection replaced the instance and reset trim. Investigate that UI behavior without treating it as an audio-state failure. The temporary standard-path VST3 copy was removed. See [OBS validation](VALIDATION.md#obs-013-retry). Full OBS automation and preset workflow remain open. Resolve parameter automation remains open. The vMix sample, stereo, insert-routing, preset-dialog, and recall checks passed; timed parameter automation lacks a documented vMix 29 control path. The ten established fixtures now have two provisional Open Yap conversation excerpts and one provisional OSF computer-microphone sequence alongside them. Source and derived hashes, extraction recipes, twelve register render paths, and twenty-four level-matched playback renders passed. Review content and effective bandwidth before treating them as approved listening material. Untreated-room examples and labeled natural plosives and sibilance remain missing. See [Validation](VALIDATION.md#provisional-conversation-samples). Live microphones, actual OBS monitoring, and A/V sync follow the sample gate.

The core's de-reverb reduces late tails between phrases. Its effectiveness in different rooms still needs listening tests. Sample limiting and integrated loudness estimation have their current scope marked in the README. Leave release licensing and signing open until the owner makes the distribution decision.

The provisional fixture spectral probe found a steep drop above 8 kHz in Open Yap channel 0 and above 12 kHz in channel 1. Keep those preview excerpts for conversation-level checks, not fine high-frequency restoration judgments. The OSF computer-mic sequence has 16–20 kHz energy, but its speech versus noise content and device processing remain unknown. See [Validation](VALIDATION.md#provisional-conversation-samples).

The DSP suite now includes generated EBU Tech 3341 cases 1–5: tone levels and gated level changes meet their ±0.1 LU targets, with case 1 checked at 44.1, 48, and 96 kHz. The Release DSP executable passed. This is a partial meter reference check, not EBU Mode certification; programme material, true peak, loudness range, and other meter requirements remain open. See [Validation](VALIDATION.md#013-sample-gate).

## Next sample gate

1. Open `build-speech/SHIFIS-Vox-listening-013-ready.zip` and score the 80 established takes. Keep `build-speech/listening-013-ready/answer-key.json` away from listeners. The ZIP also holds 24 provisional takes in a separate content-review folder; check those passages before using their scores to tune presets. No one has scored the pack yet.
2. Test several instances in a host with the editor open and closed. Record dropouts and round-trip delay at small buffers, especially 96 kHz.

`tests/prepare_listening_pack.py` rechecked thirteen fixture hashes and 104 saved WAVs for playback level, peak headroom, and copied hashes. The ZIP has score sheets and attribution, excludes the answer key, and has SHA-256 `7c41e041eb3a0531222dfdd78f10beec73e9a7884a2a5d9eaec4817d02a9c059`. The ZIP and third-party audio are ignored by Git. Four official Alba 48 kHz preview WAVs in ignored `build-speech/alba-review` are consonant candidates; `tests/alba-candidates.json` records their hashes and URLs. Their hemi-anechoic recording does not fill the untreated-room gap. [Validation](VALIDATION.md#blinded-listening-pack)

The Release DSP probe now times eight fully enabled instances at three sample rates and three block sizes. Two runs kept every median and 99th-percentile callback below the corresponding block window. The first run had isolated 96 kHz, 64- and 128-frame worst callbacks above their windows; the second run did not repeat them. Both CTest suites passed after the probe change. The timing remains host-free evidence. [Validation](VALIDATION.md#013-sample-gate)

The release security review found no allocation, lock, file, or network path in the audio callback, no source telemetry or call-home code, and no direct network DLL imports. Preset loading validates complete records before applying values. `tests/PluginTests.cpp` now checks every truncated chain length, damaged headers, scopes, first and last indices, a nonfinite final value, trailing data, and malformed host state for an unchanged chain; both Release CTest suites passed. The DLL imports `MSVCP140.dll`, `VCRUNTIME140.dll`, and `VCRUNTIME140_1.dll`, so a clean Windows package needs a runtime prerequisite check. Static inspection does not replace a network trace or full fuzz campaign. [Validation](VALIDATION.md#release-security-and-state-audit)

The private native test installer is `build-installer/SHIFIS-Vox-0.1.3-INTERNAL-Test-Setup.exe`, SHA-256 `bedf94b75a5c09e9d09a830bf8c5c698299a03d37027252143c38de63a3d2468`. It embeds the current-editor VST3 binary with SHA-256 `983f50a06fcdc12ba65b7dd5d84e6678ae2e471f781fc0357c6dba01b71a1a28`. A full EXE launch installed into an isolated local target, a second launch reported already installed, and uninstall removed it. Extraction and payload-hash checks passed. The normal machine-wide UAC path and another-system host scan have not been exercised. [Installer instructions](installer/README.md) · [Evidence](VALIDATION.md#private-test-installer)
