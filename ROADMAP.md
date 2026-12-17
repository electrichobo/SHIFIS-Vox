# Roadmap

## 1. Windows alpha

- [x] Research VST3 host support and document the intended order and starting values.
- [x] Build a mono and linked-stereo chain with all requested stages and a native control-room editor.
- [x] Replace the stage dropdown with an always-visible, numbered 15-link signal path and a settings panel for the selected link. Check every link at the minimum editor size.
- [x] Give the editor a more physical control-room finish while keeping the chain readable at its 900 × 700 minimum.
- [x] Set the control-panel backdrop to dark slate blue while keeping the existing controls and settings plate.
- [x] Add stage presets, full presets, factory profiles, and DAW state recall to the code.
- [x] Add repeatable DSP checks and a timing probe.
- [x] Verify native OBS scan, editor, stereo recording, and cross-version scene recall. [Results](VALIDATION.md#obs-studio-3310-beta1)
- [x] Add a five-second input gain check, expander timing, dehum harmonic count, limiter release, and versioned preset migration.
- [x] Scan and record with the 0.1.2 bundle in the isolated OBS 33.1 portable profile.
- [x] Research the fixed order and add conservative low, middle, and high register starts. Run an objective 40-render sample gate.
- [x] Fix the limiter-enable transition that could pass an over-ceiling sample; add its regression.
- [x] Discover, insert, open, play, render, and reopen the 0.1.3 effect in a Resolve 21.2 scratch project. Restore the original VST scan paths.
- [x] Add two provisional, licensed conversation excerpts with source and derived hashes; run register and level-match checks without preference scoring.
- [x] Add a provisional computer-microphone neutral-speech sequence with six original hashes and a reproducible assembly script; run mechanical render checks.
- [x] Add repeatable EBU Tech 3341 tone and gating checks for the loudness meter at 44.1, 48, and 96 kHz where applicable.
- [x] Verify the 0.1.3 editor, input-trim control, and recorded processing of a mono speech file in an isolated OBS 33.1 portable profile. [Results](VALIDATION.md#obs-013-retry)
- [x] Verify enabled and bypassed 0.1.3 exports from a true 1.0 Resolve track; six speech windows differed by 12.04 to 12.30 dB with -12 dB trim.
- [x] Verify enabled and bypassed 0.1.3 exports from a stereo source on a 2.0 Resolve track; both channels changed by about 12 dB and remained distinct.
- [ ] Verify parameter automation in Resolve.
- [x] Confirm 0.1.3 audio-state recall by recording immediately after OBS restart without opening the filter; the saved -12 dB trim remained active.
- [x] Compare enabled and bypassed 0.1.3 Resolve exports in a separate scratch copy; six speech windows differed by 12.04 to 12.30 dB with -12 dB input trim.
- [x] Measure spectral-band content of the three provisional fixtures; flag the conversation preview's steep upper-band drops before listening.
- [x] Open the rebuilt 15-link editor in Resolve 21.2 and portable OBS 33.1.0-beta1. Confirm saved -12 dB trim, Tonal EQ heading, visible links, and global bypass labels in the host.
- [x] Record separate dry and processed tracks with the rebuilt VST3 in portable OBS; five speech windows differed by 12.06 to 12.48 dB with -12 dB trim.
- [x] Check Resolve's available-plugin status after an empty Effects search. It reported SHIFIS Vox loaded successfully, and the saved insert opened. The temporary system VST3 copy was removed after host tests.
- [ ] Reproduce the earlier empty OBS filter selector after a long scan. It displayed SHIFIS-Vox in the December 16 current-editor run, so the earlier case is not yet explained.
- [ ] Finish keyboard focus, screen-reader, resizing, native preset-dialog, and host project-recall checks for the new editor. The saved -12 dB trim was visible on opening in both hosts, but the full workflow remains open.
- [ ] Investigate why Resolve's Fairlight Effects search remained empty while its available-plugin list reported a successful load and the saved insert opened.
- [x] Resume vMix 29.0.0.49 on a blank session. Discover and insert the rebuilt VST3 on Master, open the 15-link editor, and save an isolated preset with -12.0 dB input trim.
- [x] Reopen the vMix scratch preset after owner-approved External Output stop. Verify the saved -12.0 dB trim in the editor and record enabled and bypassed Master WAVs from the same mono speech file. The processed capture was 12.09 dB lower in RMS. Restore recording settings and remove the temporary system VST3 copy.
- [x] In vMix 29, record distinct left and right speech through Master and input inserts, compare host bypass, check native stage and chain preset scope, live editor changes, on/off shortcuts, and extended scratch preset recall. Restore recording options and remove the temporary VST3 copy. [Results](VALIDATION.md#vmix-29-extended-stereo-and-preset-checks)
- [ ] Establish timed parameter automation in vMix if a supported host control path is available. vMix 29 documents plug-in on/off/show shortcuts but no per-parameter lane or value-setting command; live editor control passed.

## 2. Bulk listening pass

Start this section after the feature set and host checks above are complete. The 0.1.1 randomized playback pack is exploratory material and is held until then. Use the [release-candidate playbook](PLAYBOOK.md#route-to-a-release-candidate) for acceptance checks.

1. Review the three provisional fixtures for spoken content and usable bandwidth. The spectral probe flagged steep upper-band drops in both conversation previews; listening review is still needed. Add untreated-room recordings and timestamped natural plosives and sibilance to the ten established fixtures. Check the computer-mic fixture for device processing before using it to judge restoration. Keep source and derived hashes in the fixture manifest.
2. **Pack prepared:** dry and all seven factory profiles were rendered and playback-matched for ten established fixtures. `tests/prepare_listening_pack.py` rechecked and randomized those 80 takes; it separated 24 provisional takes for content review. The answer key stays outside the shareable pack. [Evidence](VALIDATION.md#blinded-listening-pack)
3. Have human listeners score intelligibility, low-end weight, consonant damage, pumping, and preference on identical passages.
4. Change presets only for repeatable listening findings, then rerender the full batch.
5. The host-free eight-instance timing probe now covers 44.1, 48, and 96 kHz at 64, 128, and 1,024 frames. Continue with multiple instances in a host, editor open and closed, dropout checks, and round-trip monitoring latency. Investigate small-buffer 96 kHz outliers in a controlled host run. [Results](VALIDATION.md#013-sample-gate)

## 3. Prepare a release

- Extend the partial EBU Tech 3341 tone checks to authentic programme vectors, maximum readings, loudness range, and full meter behavior. Measure inter-sample peaks. Evaluate an optional lookahead true-peak mode against an explicit latency budget.
- Evaluate a loudness-matched comparison and a difference monitor for restoration after the bulk pass shows a need for either control.
- Check keyboard and screen-reader workflows in each host, and verify high-DPI layouts and preset errors.
- After sample approval, test live microphones, monitoring delay, and A/V sync without changing factory presets from one room.
- Decide the distribution license and installer/signing path before publishing binaries.
- [x] Package the host-tested 15-link editor in a separate internal ZIP and verify its packed binary hash. Keep public packaging open until licensing, notices, clean-install checks, and signing are settled. [Evidence](VALIDATION.md#always-visible-signal-path-editor)
- [x] Audit the callback, preset loader, and direct DLL imports for release security; add malformed and truncated preset regression checks. [Evidence](VALIDATION.md#release-security-and-state-audit)
- [x] Build a private, hash-checked Windows test EXE from the current 15-link VST3. Exercise extraction, isolated install, repeat install, and uninstall. [Instructions](installer/README.md)
- Confirm the Windows Visual C++ runtime prerequisite on a clean machine or include the redistributable through the chosen installer.
- Test the EXE on another clean Windows machine, including elevation, host discovery, processing, and Installed apps removal. The current check used an isolated local target.
- Trace network behavior in an isolated host before making the final offline-package claim; the source and direct-import checks are static evidence.
