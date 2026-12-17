# Playbook

## Work a change

1. Use one owner per source file for concurrent edits. Pair a DSP change with a check that can hear or measure the regression it could cause.
2. Update the README when behavior changes, the roadmap when work moves, and the handoff when the build or verification status changes.
3. For decisions involving host ABI, sound, privacy, release licensing, or delayed audio, ask **What would make this wrong?** Record the failure case and the evidence needed in [Research](RESEARCH.md).
4. Keep work moving on reversible choices. Bring the owner publication terms and product choices where an assumption would materially change the outcome.

Use [Validation](VALIDATION.md) for repeatable audio measurements and host results. Record whether a result came from measurement, operator listening, or inspection. Keep source recordings, captures, and probe tools in ignored build directories.

## Development team

| Role | Owns or reviews |
| --- | --- |
| Project manager | Milestones, acceptance checks, build status, and handoff |
| Programming expert | Architecture, maintainable C++, interfaces, and performance |
| Audio engineer | Listening protocol, gain staging, ordering, and preset tuning |
| Plugin developer | VST3 buses, automation, host recall, editor integration, and latency reporting |
| Cybersecurity specialist | Offline behavior, dependency provenance, preset bounds, and release review |
| QA specialist | Repeatable DSP tests, host/version matrix, and regression evidence |
| Everyday operator | Setup time, understandable controls, and common host workflows |
| Graphic designer | Console hierarchy, titles, metering, focus states, and scaling |

Each role assigns responsibility for a review or a change. Spawn scoped agents when parallel work fits the task or use the perspectives directly. The advisory board adds supportive, skeptical, twenty-year broadcast, blunt, unconventional, and independent perspectives for decisions with consequences. Its prompts live in [Research](RESEARCH.md#advisory-review).

## Audio and state contracts

- Keep allocations, locks, file access, network operations, and UI work out of the audio callback.
- Preserve parameter IDs and version-one preset indices. Version two appends four controls after `meterOn`. A version-one load fills those controls with defaults. Reject missing or extra records before changing any parameter. Exercise host recall when adding a parameter.
- Keep the five-second gain check read-only until the operator selects **Apply trim**. An invalid reading must never adjust gain.
- Keep signal paths serial and preserve downstream settings through bypass. Test toggles on a sustained source and on speech.
- Keep releases offline. Review dependency changes for network behavior and licensing. Keep user presets and test audio out of Git.
- If a host's Effects search is empty, check its plugin-status list and a saved insert before calling the VST3 undiscovered. Record which path and binary hash the host loaded.

## Console direction

The editor takes its cues from a broadcast control room. Energy 2, rhythm 2, motion 1.

- A dark slate-blue backdrop separates the signal path from the matte green-black control surfaces. Amber marks meter readings and the selected EQ point. Keep the background quiet enough for long live sessions.
- A pair of peak meters sits above an always-visible, numbered signal path. Each link shows its enabled or bypassed state; selecting one opens its controls beside the path. Global bypass makes the audio links read Paused while preserving each local setting. The loudness endpoint reads Metering when enabled.
- Physical-style knobs and visible value fields support both quick changes and precise entries. The numbered EQ graph uses the same DSP response as the processor. Controls remain available for keyboard editing.
- Knob rims, engraved ticks, segmented peak rails, and shallow switch bevels carry the hardware feel. Keep the effects restrained: numeric values, bypass words, and keyboard focus must remain easier to read than the decorative machining.
- A plain text name identifies the product while the identity is in development. Meters animate in response to input.

Use the requested ADHD, Humanizer, and Antislop skills when updating the docs and editor. Apply Antislop's design, interaction, and accessibility checks with evidence from an actual host before release.

## Route to a release candidate

Work through these gates in order. Record the result in [Validation](VALIDATION.md), update the [Roadmap](ROADMAP.md), and keep the [Handoff](HANDOFF.md) pointed at the latest reproducible build. A failed check becomes a specific fix and a repeat of that check. Keep using sample recordings until all sample gates pass; live microphone work follows.

### 1. Freeze the candidate feature set

- Inventory every original stage, its bypass, host parameter, help text, and stage preset. Check that the whole chain and host project state recall the same settings.
- Retain one documented chain order per candidate. Run targeted sample probes before changing the order, especially for deplosive versus high-pass and de-esser versus compression.
- Keep the low, middle, and high register starts conservative. Their 60, 75, and 90 Hz cutoffs are initial choices. Pitch alone cannot choose EQ, de-essing, compression, or restoration.
- Keep claims exact. A sample limiter is a sample limiter. Integrated loudness is an estimate until reference-vector validation supports a stronger claim. The current de-reverb acts mainly on tails between phrases.

### 2. Pass the sample corpus

- Keep a manifest of source URL and revision, original and derived hashes, source license and redistribution terms, sample rate and effective bandwidth, device and room labels, gain calibration, and defect timing. Include low, middle, and high voices; quiet and emphatic speech; natural plosives and sibilants; hum; fan or crowd noise; and untreated-room reflections. Add conversational and laptop-mic recordings before judging presets.
- Review provisional recordings for actual speech content, clipping, processing, and usable bandwidth before promoting them to the listening set. The two Open Yap excerpts and one OSF computer-microphone sequence have passed hash and rendering checks but still need this content review. The MP3 preview cannot settle fine sibilance questions; the OSF sequence was assembled from separately normalized sentences and has an unknown device model.
- Render every factory profile and a dry reference from the same input with fixed blocks. Check length, finite samples, channel linkage, peak ceiling, saved-state recall, and whether each enabled processor acts on its intended defect.
- Measure low-band retention, consonant-band change, gap reduction, gain reduction, and artifacts on the impaired samples. Use these measurements to reject broken settings, not to assert that a voice sounds better.
- After the feature set and objective checks pass, prepare a randomized, playback-loudness-matched pack. A human listener scores clarity, body, sibilance, pumping, word endings, and preference on the same passages. No profile is called ideal from meters alone. Repeat a failed profile on more than one speaker or recording before changing its default.
- Use `python tests/prepare_listening_pack.py --output build-speech/listening-013-ready` to check fixture hashes, saved playback level, peak headroom, and copied files. Share only the `pack` folder or its ZIP; keep `answer-key.json` outside the listener's copy. Start with the ten established fixtures. Review the three provisional sources for content and device limits before using their ratings to change a preset.

### 3. Prove host and performance behavior

- Use only scratch OBS profiles and scratch vMix or Resolve productions. Never save over an existing user project. Keep sample audio in ignored build folders.
- In OBS 33.1 or later, vMix, and Resolve, check scan, native editor, mono and stereo audio, bypass, automation, stage and full presets, reopen and recall, and rendered output. Record host version and VST3 binary hash for every result.
- Resolve 21.2 has measured enabled and bypassed exports from both a true 1.0 track and a 2.0 track carrying distinct left and right speech. The mono track feeds a stereo main bus. Keep parameter automation open.
- vMix 29 passed Master and input insert renders with distinct stereo speech, host bypass, stage and chain preset dialogs, live editor trim, on/off shortcuts, and scratch production recall. Use the ignored `build-vmix` extended preset for further host checks. vMix 29's documented shortcuts do not provide a per-parameter automation path; treat timed automation as unverified. The original recording path and WAV option were restored, and the temporary VST3 copy was removed. [Evidence](VALIDATION.md#vmix-29-extended-stereo-and-preset-checks)
- Test 44.1, 48, and 96 kHz; 64 to 1,024 frame blocks; editor open and closed; and several simultaneous instances. Record average and worst callback duration, audio dropouts, and host-reported latency. The candidate keeps zero added samples unless a measured sound-quality benefit justifies a latency change.
- Run the DSP and plugin suites and pluginval strictness 8 against the exact candidate bundle after the last source change.

### 4. Move to live sources

Start only after the sample and host gates pass. Test microphones and rooms with the operator present. Check interface clipping, monitoring delay, A/V sync, and long-session fatigue. Record adjustments as microphone and room examples; do not silently rewrite the factory profiles from one live setup.

### 5. Review the candidate package

- Audit the audio callback for allocation, locks, file access, UI work, and networking. Fuzz preset headers, scopes, lengths, numeric ranges, and legacy migration. Verify no telemetry or call-home behavior in source and dependencies.
- Validate loudness and true-peak claims against published vectors or keep the current qualified labels. Delivery loudness belongs to the full programme, which may also contain music and effects. [ITU-R BS.1770-5](https://www.itu.int/rec/R-REC-BS.1770-5-202311-I/en) · [EBU R 128](https://tech.ebu.ch/publications/r128/)
- Decide JUCE distribution terms before any public binary. The pinned JUCE 8 framework has its own licence, separate from the MIT-licensed Steinberg VST3 SDK. Record the chosen path, notices, and any signing or installer decision. [JUCE 8 licence](https://juce.com/legal/juce-8-licence/) · [Steinberg VST3 licensing](https://steinbergmedia.github.io/vst3_dev_portal/pages/FAQ/Licensing.html)
- Package only the VST3 bundle and required notices. Build from a clean checkout, hash the binary and archive, verify the archive contents, and install it in a clean test host before tagging the release candidate.
- On a clean Windows install, verify the Visual C++ runtime needed by the VST3 DLL is present or supplied by the installer. Capture a short network trace during scan, editor open, and processing to check the offline claim beyond static source review.
- For private cross-system checks, build the [test installer](installer/README.md) from the exact host-tested bundle. Transfer it with its SHA-256, close hosts before installing, and check the loaded VST3 hash after the host rescans. Remove it through Installed apps. Do not treat a local isolated-folder install as a clean-system pass.
