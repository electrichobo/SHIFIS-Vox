# SHIFIS-Vox

Build and open SHIFIS-Vox inside a VST3 host. This Windows x64 alpha is a single insert for spoken voice, from input trim to final loudness. The plugin processes audio locally and contains no network client, telemetry, or language model.

## Build and load

1. Install Visual Studio 2022 C++ Build Tools with the Windows SDK and CMake 3.24 or later.
2. Run these commands from the repository root.

   ```powershell
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release --parallel
   ctest --test-dir build -C Release --output-on-failure
   ```

3. Scan the complete bundle at `build/SHIFISVox_artefacts/Release/VST3/SHIFIS-Vox.vst3` from your host. For standard Windows scanning, copy the bundle folder into `C:\Program Files\Common Files\VST3`. Some machines require administrator access to that folder.
4. Add SHIFIS-Vox to a mic or dialogue track and open its editor from the host's effect controls.

CMake downloads a pinned JUCE archive during configuration. For disconnected builds, pass `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path-to-extracted-JUCE>`. To build the DSP tests alone, configure with `-DSHIFIS_BUILD_PLUGIN=OFF`. Pass `--benchmark` to the test executable for a synthetic, host-free timing run.

OBS Studio 33.1.0-beta1 passed scan, editor, stereo Media Source recording, and saved-state checks with 0.1.1. The 0.1.3 bundle opened its editor and processed a mono speech file into a stereo OBS recording in an isolated portable profile; a -12 dB trim produced a roughly 12 dB recorded level change and remained active after restart. Resolve 21.2 discovered, inserted, opened, played, exported, and recalled the 0.1.3 insert in a scratch project. A separate copy rendered processed and bypassed tracks, including a true 1.0 mono track and a 2.0 track with distinct speech in each channel. The -12 dB trim produced roughly 12 dB of change in each channel. Choose the native VST3 audio filter in an OBS build that includes it. OBS 32.2.1 uses its VST 2.x filter. vMix 29.0.0.49 processed distinct left and right speech through both Master and input inserts; host bypass, native stage and chain presets, live editor changes, and scratch production recall passed. See [validation](VALIDATION.md#vmix-29-extended-stereo-and-preset-checks) for measured results and limits.

## Set up a voice

1. Load **Close-mic studio** for a quiet room, or **Live broadcast** for gentle control between phrases. **Clean starting point** leaves the sound mostly untouched. **Room noise cleanup** enables steady-noise reduction. The **Low**, **Middle**, and **High register start** profiles use 60, 75, and 90 Hz high-pass cutoffs with optional processing off. If unsure, start with Middle; adjust by what the recording needs.
2. Speak at your loudest expected level. On **Input**, run **Check gain** for five seconds, then select **Apply trim** if its suggestion is valid. If the incoming signal clips, lower interface gain first. You can also set trim manually using the -6 dBFS meter marker. Factory profiles preserve the input trim.
3. Follow the numbered signal path from top to bottom. All 15 links stay visible, with **On**, **Bypassed**, or **Metering** shown on each row. Select a link to see its explanation and controls beside the path. Its **Active** switch bypasses that link while downstream settings stay intact. **Bypass all** pauses the audio processors without changing their individual settings. Tonal EQ supports ten points with bell and shelf shapes. Select a band to adjust it with the knobs or drag the numbered point.
4. Save a stage or the whole chain to a local preset file. The host also stores plugin state with the project.

The editor sets its green-black controls and recessed settings plate against a dark slate-blue backdrop. Segmented peak rails, engraved knob ticks, and beveled switches add the hardware feel. Numeric readouts and text states remain the source of truth.

The current 15-link editor opened in Resolve 21.2 and portable OBS 33.1.0-beta1 with the saved -12 dB input trim. A host check caught and fixed a stale Tonal EQ heading. OBS recorded separate dry and processed speech tracks with the rebuilt VST3. Native stage and chain dialogs passed in vMix; keyboard navigation and resizing remain to be checked in hosts. [Validation](VALIDATION.md#always-visible-signal-path-editor) records the results and limits.

In this workspace, private host checks can use the ignored current-editor internal ZIP under `build-release` or the raw VST3 bundle from the Release build. The older `SHIFIS-Vox-0.1.3-Windows-x64.zip` contains the previous dropdown editor. Neither archive is a public release package.

The Windows VST3 currently links against the Microsoft Visual C++ runtime. A clean-install check must confirm that runtime before a public package is offered. The source and direct DLL imports have been reviewed for offline behavior; an isolated-host network trace is still part of the release gate. [Audit](VALIDATION.md#release-security-and-state-audit)

For another Windows system you own, the [private test installer](installer/README.md) is at `build-installer/SHIFIS-Vox-0.1.3-INTERNAL-Test-Setup.exe` after running its build script. It installs the current 15-link VST3, checks its hash and runtime prerequisite, and adds an uninstall entry. Keep this unsigned package private while the JUCE distribution decision remains open.

## What the alpha does

The signal runs through input trim, declick, deplosive, high-pass, dehum, denoise, room-tail reduction, expander, corrective EQ, de-esser, compressor, ten-band tonal EQ, output trim, sample-peak limiter, and loudness metering.

Sample validation includes ten established speech fixtures, two provisional natural-conversation excerpts, and one provisional computer-microphone sequence. A blinded pack now holds 80 verified, level-matched takes from the established set and 24 provisional takes for content review; the answer key is kept outside the shareable ZIP. No listener has scored it yet. [Validation status](VALIDATION.md#blinded-listening-pack)

The expander has attack and release controls, the dehum stage can notch one to three harmonics, and the limiter has a release control. The gain check only reads incoming peaks while it runs. It never stores audio or changes trim until you select **Apply trim**. Speaking pitch does not determine corrective EQ, de-essing, or compression, so the register starts leave those stages bypassed.

The DSP adds zero samples of buffering. The host and interface still buffer audio. The limiter controls sample peaks and the meter reports dBFS peaks. The integrated LUFS reading uses approximate gating. Restoration uses conservative time-domain algorithms. Room-tail reduction works in gaps between phrases. The 0.1.1 factory changes came from [measurements on real speech](VALIDATION.md). Bulk human listening begins after the feature and host checks in the [roadmap](ROADMAP.md).

Project notes live in [Roadmap](ROADMAP.md), the [release-candidate Playbook](PLAYBOOK.md#route-to-a-release-candidate), [Handoff](HANDOFF.md), and [Research](RESEARCH.md). The private development build uses [JUCE](https://github.com/juce-framework/JUCE/blob/8.0.18-security/LICENSE.md). Distribution terms are an open release decision.
