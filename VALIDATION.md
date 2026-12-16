# Speech tuning and OBS validation

## 0.1.3 sample gate

The Release build and both CTest suites passed after adding three register starting profiles and fixing the limiter-enable ceiling leak. Tracktion pluginval 1.0.4 passed the VST3 at strictness 8. The limiter regression drives an above-ceiling sample while turning the limiter on; the enabled output now stays at or below its sample ceiling throughout the transition.

The 0.1.3 VST3 binary SHA-256 is `7a6bbf3941967dae82b8e1531cc782777b526803ed0739e3f0a97f99bd998be5`. The Windows x64 archive SHA-256 is `d1d65fac07fffe102fb6e69c6b88d46de4f5f3d3b709942b2d155ad59dd52860`.

The DSP test suite now generates stereo 1 kHz references based on [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf), cases 1–5. It checks momentary, short-term, and integrated readings for cases 1–2 and integrated readings for the three gating/level-change cases, all within the published ±0.1 LU tolerance. Case 1 runs at 44.1, 48, and 96 kHz. The Release DSP test executable passed. This covers those generated tones only; authentic programme material, true-peak tests, loudness range, and the complete EBU Mode requirements remain open. The product still labels integrated loudness an estimate.

### Resolve 21.2 Studio scratch test

The test used a new local project, `SHIFIS-Vox Host QA 2026-12-15`, and a new timeline with `clean-bdl.wav`. Existing projects were not opened. A temporary VST scan path to the 0.1.3 build made SHIFIS-Vox appear in Fairlight's VST Effects browser. The effect inserted in Audio 1 / Slot 1, and its native editor opened with the profile, stage, bypass, trim, and meter controls.

Transport advanced through the sample. An audio-only export completed to `build-resolve/shifis_resolve_013_clean_bdl.wav`: stereo 24-bit PCM at 48 kHz, 430,000 frames, peak -4.89 dBFS, and RMS -23.10 dBFS. The scratch project saved and reopened with the insert visible. These observations show discovery, editor, transport, export, and insert recall. That first export was non-silent but had no bypassed comparison at the time. The source was placed on a 2.0 track; a true mono plug-in bus and stereo source remain untested.

Resolve's original three VST scan paths were restored in their original order, the temporary path was removed, and Resolve closed. vMix insertion remains open and is paused at the owner's request.

A later dry/wet comparison exported a backup of the scratch project to ignored `build-resolve/shifis_host_qa_before_comparison.drp`, then imported it as `SHIFIS-Vox Resolve Compare 2026-12-15`. Automatic approval review initially deferred that import because of an account usage limit. The same import succeeded after the stated reset; the original scratch project was not edited.

In the comparison copy, the SHIFIS-Vox insert opened at 0 dB trim. The operator set -12.0 dB and rendered `build-resolve/shifis_resolve_013_wet_minus12.wav`. The insert was then bypassed, without changing its trim value, and `build-resolve/shifis_resolve_013_bypass.wav` was rendered with the same Audio Only preset. Both jobs completed. Each output is 48 kHz, stereo, 24-bit PCM with 430,000 frames; the mono source appears identically in both output channels. After decoding to PCM16 for measurement, six one-second speech windows beginning at 1 through 6 seconds had processed RMS 12.04 to 12.30 dB below bypass. One aligned two-second window had 0 ms coarse offset and a 12.09 dB difference. This isolates a rendered plug-in effect in Resolve. It does not measure monitoring latency or a true mono plug-in bus. The insert was restored to active with -12.0 dB trim, and the comparison project was saved.

The same comparison project now has a separate `SHIFIS-Vox mono bus fixture` timeline. Resolve's scripting API reports Audio 2 as `mono`; its mixer displays `1.0`, and the mono `clean-bdl.wav` clip is on that track. The empty default stereo Audio 1 track was disabled. SHIFIS-Vox opened in Audio 2 / Slot 1. With -12.0 dB trim, the active and bypassed Audio Only jobs produced `build-resolve/shifis_resolve_013_mono_wet_minus12.wav` and `build-resolve/shifis_resolve_013_mono_bypass.wav`. Both completed as 48 kHz, stereo, 24-bit PCM with 430,000 frames because the track feeds a stereo output bus. Their decoded left and right channels match exactly. Six one-second speech windows beginning at 1 through 6 seconds differed by 12.04 to 12.30 dB; the aligned 2–4 second window differed by 12.09 dB with 0 ms coarse offset. This verifies rendered processing on a true mono track. It does not prove the final output bus is mono or measure monitoring latency. The insert was restored to active at -12.0 dB, and the comparison project was saved.

The installed vMix 29 test launch did not expose a window, and no vMix preset was opened or changed. Its [vendor guide](https://www.vmix.com/help29/AudioPlugins.html) documents automatic discovery of installed 64-bit VST3 plug-ins. A vMix result requires a blank scratch preset; host support alone is not a plug-in verification. Further vMix tests are paused at the owner's request.

### OBS 0.1.3 retry

The retry used the isolated portable OBS 33.1.0-beta1 folder, its `SHIFIS Vox 013 mono` scene and profile, and the exact 0.1.3 VST3 (SHA-256 above). OBS was launched from its `bin/64bit` working directory. The earlier missing-locale launch used the wrong working directory. OBS's VST3 scan found SHIFIS-Vox after a temporary copy to the standard Windows VST3 folder. The native filter selector showed the plug-in, and its editor opened with moving meters and an accessible Input trim control. The operator set trim to -12.0 dB. The user-installed OBS profile and existing projects were not opened or changed.

The scratch scene played `clean-bdl.wav`, a 48 kHz mono speech fixture, through separate dry and filtered Media Sources. OBS recorded two stereo AAC tracks in `build-obs/recordings/2026-12-15 18-32-40.mkv`. Both decoded to 62.635 seconds. Across five two-second speech windows beginning at 2, 6, 10, 14, and 18 seconds, filtered RMS was 12.05 to 12.23 dB below dry. This is consistent with the -12 dB input trim and confirms plug-in audio reached the recorded track. The earlier retry capture at 18:23 had identical dry and wet audio because OBS's VST3 selector was empty during the scan; it is excluded from the passing result. The +2.5 ms coarse alignment of the two independently started Media Sources is not a plug-in latency measurement. OBS routed the mono file through a stereo recording bus, so this test does not verify a true mono plug-in bus.

The saved scratch scene contained the installed VST3 path and state with -12 dB trim. On restart, OBS's `18-34-27` log says it applied and initialized SHIFIS-Vox at startup and reported zero plug-in latency. Its 877-entry VST3 scan took 134.7 seconds. After the scan, the filter dialog nevertheless showed an empty selector. Manually selecting SHIFIS-Vox reopened its editor at 0 dB trim; that action replaced the instance and therefore did not test the saved audio state.

For a controlled recall test, the operator selected SHIFIS-Vox again, set trim to exactly -12.0 dB, closed OBS, and confirmed the scratch scene stored that float value in `vst3_state`. On the next startup, no filter control was opened or changed. The `18-55-10` log records successful startup initialization and zero reported plug-in latency. OBS recorded separate dry and processed tracks in `build-obs/recordings/2026-12-15 18-55-42.mkv`; both decoded to 32.640 seconds. In speech windows at 2, 6, 10, and 14 seconds, processed RMS was 12.05 to 12.25 dB below dry. A quieter 18-second window was 13.00 dB below dry. This confirms that the saved -12 dB audio processing state survived restart. The two independently started Media Sources had an 85 ms coarse alignment offset, which is not a plug-in latency measurement. The empty selector display after a scan remains a host UI issue to investigate. The temporary standard-path test bundle was removed after OBS closed; other installed VST3s and the user's OBS profiles were untouched.

`tests/probe_register_profiles.py` rendered dry, low, middle, and high starts on all ten existing 48 kHz mono fixtures. It checked 40 output files for finite samples, equal length, and the sample ceiling. On this corpus, its 60–200 Hz one-pole body estimate for the 90 Hz start was 0.04 to 0.57 dB below the 60 Hz start. The highest profile sample peak was -4.48 dBFS from inputs calibrated to -6 dBFS. These values show a small, orderly cutoff effect on these samples. They do not establish which profile sounds best. The full report is local at `build-speech/register-probe.json`.

The Release synthetic stereo benchmark at 48 kHz and 128 frames per block processed 20 seconds in 46 ms with defaults and 263 ms with every stage and all ten EQ bands active, or about 0.23% and 1.31% of one core in that run. The benchmark excludes the host and device driver and is an average, not a worst-callback measurement.

An eight-instance synthetic stress run with every stage and all ten EQ bands active measured 0.439 ms median, 0.799 ms at the 99th percentile, and 1.133 ms worst for eight serial 128-frame callbacks. The corresponding 48 kHz host block lasts 2.667 ms. This is a local host-free probe with a repeating synthetic buffer; it does not establish worst-case timing inside OBS, vMix, or Resolve.

The full 0.1.3 mechanical render completed dry plus seven profiles on all ten fixtures. All 80 saved playback WAVs matched their per-fixture target within 0.058 LU when reread from disk. This verifies rendering and playback-level preparation; no human preference score was assigned. The ignored report and audio are under `build-speech/bulk-013`.

The established corpus has six short clean read utterances and four controlled impairments. Two provisional conversation excerpts and one provisional computer-microphone fixture now supplement it. Untreated-room recordings with documented response and timestamps for natural plosives and sibilance are still missing. [Edinburgh DR-VCTK](https://datashare.ed.ac.uk/handle/10283/3038) may supply paired device and office response. Check licenses and effective bandwidth per file before inclusion.

The checked-in `tests/fixture-manifest.json` identifies all thirteen local WAVs by SHA-256. `python tests/check_fixture_manifest.py build-speech/inputs` verified their hashes and mono 48 kHz PCM16 formats. This check catches a changed sample before a future profile comparison uses it.

### Provisional conversation samples

The creator's [Open Yap 1K sample](https://huggingface.co/datasets/TheAgenticDataCompany/open-yap-1k/blob/main/README.md) is marked CC BY 4.0. Its dataset card says speakers registered, consented, and were paid. The local source is `preview/conv_04692967d40e.mp3`, SHA-256 `8195988ab1864957ab1a7a611ad4b78c40651f91fcc47c2fb1fe81fced54b57b`. Attribution: The Agentic Data Company, Open Yap 1K sample, CC BY 4.0. The preview is a lossy stereo listening copy with each speaker on a separate channel. It is not the lossless original track.

`tests/extract_open_yap.py` extracts 20 seconds from channel 0 at 219 seconds and channel 1 at 161 seconds, normalizes each excerpt to a -6 dBFS sample peak, and adds 0.75 seconds of silence before and one second after. The script reproduced both manifest hashes with FFmpeg 9.0.2 and NumPy. The WAVs and source MP3 remain in ignored `build-speech`; no third-party audio is committed.

The register probe checked eight more paths: dry and the three register starts on each excerpt. All were finite, equal length, and within the sample limiter ceiling. The 90 Hz start lowered its 60–200 Hz body estimate by 0.06 dB on channel 0 and 0.15 dB on channel 1 relative to the 60 Hz start. Sixteen more dry/profile renders were saved and level matched to -23 LUFS per excerpt; the report displays all playback values as -23.000 LUFS. These checks prepare playback and confirm a small cutoff effect. No listener has verified the excerpt content, voice suitability, or sound preference. The preview's MP3 encoding makes it a poor source for fine sibilance or codec-artifact judgments. Reports are under `build-speech/register-conversation-probe.json` and `build-speech/conversation-013`.

`tests/probe_fixture_bandwidth.py` measures mean spectral power in 2 kHz bands on active 2048-sample windows, relative to 1–4 kHz. It found channel 0 at -19.8 dB for 6–8 kHz and -53.5 dB for 8–10 kHz. Channel 1 measured -27.4 dB for 10–12 kHz and -54.6 dB for 12–16 kHz. Both files had -6.0 dBFS sample peaks and no near-full-scale samples. Those steep drops limit their use for judging high-frequency restoration; they do not prove the original microphone bandwidth. A VCTK reference measured -12.2 and -16.9 dB in its 6–8 and 8–10 kHz bands by the same method. Run with `PYTHONPATH=build-speech/python-deps` and the WAV paths; no third-party audio is committed.

### Provisional computer-microphone sample

The [Trustworthy Intent in Speech corpus](https://doi.org/10.17605/OSF.IO/45D8J) by Constantina Maltezou-Papastylianou, Reinhold Scherer, and Silke Paulmann is CC BY 4.0. Its [paper](https://www.nature.com/articles/s41597-025-05267-3) says participants used their personal computers and microphones in quiet rooms. The released recordings were standardized to 48 kHz mono PCM and normalized by the dataset authors. The exact microphone model and any prior device processing are unknown. The six downloaded neutral-intent files for speaker 1898 are listed with original SHA-256 hashes in `tests/assemble_osf_neutral.py`; the OSF source README and WAVs are kept in ignored `build-speech/osf-neutral`.

The script joins those six sentences in filename order with 0.3-second silent gaps, adds 0.75 seconds of lead-in and one second of tail, and scales the assembled peak to -6 dBFS. It reproduced manifest hash `1928e59264b0dfa09372a4ab5e7fbaeb4e2feac775be09a17e4fdb0a0096440c` twice. This is a constructed sequence, not continuous natural delivery. Its dry and three register starts passed finite, length, and sample-ceiling checks. The 90 Hz start lowered the 60–200 Hz body estimate by 0.30 dB relative to the 60 Hz start. Dry plus seven profiles rendered and their saved playback files report -23.000 LUFS each. The bandwidth probe found energy through 16–20 kHz at -28.2 dB relative to 1–4 kHz, but cannot tell whether that energy is speech, noise, or device processing. No listener content or preference verdict has been assigned. Reports are local at `build-speech/register-osf-probe.json` and `build-speech/osf-013`.

A source search found no socket, HTTP, or telemetry code in `src`. The VST3's direct Windows DLL dependencies contain no WinHTTP, WinINet, or Winsock DLL. CMake may download the pinned JUCE archive while building; that is a build-time dependency, not a plugin runtime connection. This is a static review, so a release audit should still inspect the final packaged binary and dependencies.

## 0.1.2 feature gate

The 0.1.2 Release build and both CTest suites passed on Windows x64. Tests cover the five-second gain check at 48 kHz, its -6 dBFS suggestion, strict preset completeness, version-one stage migration, the dehum harmonic control, and visible input controls at the 745 × 540 editor minimum. Tracktion pluginval 1.0.4 passed the final VST3 at strictness 8. The binary SHA-256 is `22068ee36a2856251b956e4ad94966de73dd3bd6239433b4c7b1eba6c161b6c3`.

No A/B playback or human preference scoring ran during this feature gate. The earlier editor and cross-version recall result below belongs to 0.1.1. Live mic and mono checks, a 0.1.2 editor interaction pass, and vMix and Resolve checks remain open.

The final 0.1.2 bundle was copied into the isolated OBS Studio 33.1.0-beta1 portable profile. Its log reports successful VST3 initialization, an available editor, and a stereo recording with separate dry and filtered AAC tracks at 48 kHz. Both tracks decoded for 22 seconds. Five aligned two-second windows had filtered RMS 12.71 to 12.87 dB below the dry track, consistent with the scene's recalled -12.6 dB trim. This is a host rendering check, not a listening preference or plugin latency measurement. The OBS process used a hidden test window, so editor controls were not inspected in this run.

## Test material

The established corpus contains ten 48 kHz mono fixtures. Six are clean readings from six speakers. Four apply measured room response, recorded babble, generated fan and mains hum, or synthetic click and plosive probes to real speech. The impaired mixes are controlled tests and use separately recorded or generated impairments. Two provisional conversation excerpts and one provisional computer-microphone sequence are described above.

- CMU ARCTIC bdl and slt, prompts a0003 to a0005, came from a joined 24 kHz mirror. Carnegie Mellon University published the original voices under its BSD-style terms. [CMU ARCTIC](https://www.festvox.org/cmu_arctic/) · [Fixture mirror](https://huggingface.co/datasets/miragea/voice-cloning-reference-clips)
- VOiCES speaker 0307, a measured room impulse, and recorded babble came from 8 kHz tutorial assets. VOiCES was recorded by SRI International and Lab41 and released under CC BY 4.0. [VOiCES dataset](https://registry.opendata.aws/lab41-sri-voices/) · [Audio source files](https://docs.pytorch.org/audio/stable/tutorials/audio_data_augmentation_tutorial.html)
- Three native 48 kHz VCTK DPA 4035 recordings came from speakers p236, p260, and p281. The mirror revision is 0492fa00cf72afb16e753e95d0ec3439eebb07a6, rows 16007, 50003, and 5. Yamagishi, Veaux, and MacDonald released VCTK 0.92 under CC BY 4.0. [VCTK 0.92](https://doi.org/10.7488/ds/2645) · [Mirror](https://huggingface.co/datasets/thelarryproject/vctk/tree/0492fa00cf72afb16e753e95d0ec3439eebb07a6)

Each fixture has 0.75 seconds of lead-in and one second of tail padding. Its sample peak is calibrated to -6 dBFS before rendering. The reverberant clip convolves BDL speech with the VOiCES impulse. The babble and fan tests use 17 dB nominal RMS SNR over the unpadded clip. The stress clip adds defects at known times. The local build workspace contains the provenance, generation scripts, and original source licenses under build-speech. Git contains the renderer and matching script.

## Level-matched playback

1. Build the Release target with tests enabled and supply one or more 48 kHz mono PCM16 WAVs.
2. Render the dry reference and factory profiles through the plugin processor at 128 samples per block. For example, run `python tests/match_speech.py build-release/shifis_plugin_tests.exe build-speech/compare build-speech/inputs/clean-bdl.wav`. Use `--variant label:profile,param=value` to compare a candidate with a factory setting. Profile 0 is dry, and profiles 1 through 4 follow the factory menu.
3. Match the rendered WAVs using independently implemented mono 48 kHz K-weighting and the BS.1770 absolute and relative gates. The script targets -23 LUFS for comparison and can lower the whole set if sample headroom requires it. It rereads the saved files and checks that each lands within 0.1 LU of the target. The target sets the A/B playback level only. [ITU-R BS.1770-5](https://www.itu.int/rec/R-REC-BS.1770-5-202311-I/en) · [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf)
4. Compare settled gaps, quiet speech, and frequency-band energy at matched loudness. Hold perceptual decisions until a listener can compare the same passage at the same playback level.

The current session could generate and measure audio but could not receive audio for audition. The randomized WAV pairs are for human listening. Word clarity, naturalness, and preference remain unscored.

## Factory settings in 0.1.1

The first sweep rendered 100 files across ten sources and ten variants. All reached -23 LUFS. The largest error in the saved playback WAVs was 0.058 LU. An independent FFmpeg ebur128 check returned -23.0 LUFS on a dry and wet pair, the shortest VCTK fixture after clean processing, and the fan fixture with room cleanup.

The final 0.1.1 build rendered the dry reference and all four factory profiles across the same ten sources. All 50 float files were byte-identical to the corresponding selected candidates. Both Release CTest suites and Tracktion pluginval 1.0.4 at strictness 8 passed.

| Profile | Setting | Evidence |
| --- | --- | --- |
| Clean starting point | Keep the 75 Hz high-pass and sample limiter. Leave dynamics and restoration bypassed. | The low-fundamental and weak-frame checks did not establish a single preferred cutoff. In one VCTK example approximately 80% of weak-frame power was below 75 Hz. That result flags material for audition and does not classify the removed sound. |
| Close-mic studio | Use a 65 Hz high-pass, bypass corrective EQ, use a -19 dBFS compressor threshold at 2:1, and cap de-essing at 2.5 dB. | Active 75 to 220 Hz energy rose by 0.4 dB on BDL and 0.6 dB on VCTK p260 compared with 0.1.0. Peak compressor reduction on those clips was 3.7 and 2.7 dB. |
| Live broadcast | Use an 80 Hz high-pass, 2.3:1 compression, and at most 3 dB of de-essing. The expander starts at -48 dBFS with a 1.8:1 ratio and 6 dB range. | On clean VCTK p260, quiet active frames stayed within 0.1 dB of dry and settled gaps fell 8.1 dB at matched loudness. On the fan fixture the expander alone was too little for meaningful cleanup. |
| Room noise cleanup | Use an 80 Hz high-pass and 32% denoise. Leave compression, makeup gain, and room-tail reduction bypassed. | Settled-gap RMS fell 2.0 dB on the fan, 1.6 dB on recorded babble, and 2.7 dB on the measured-room fixture compared with dry. Switching room-tail reduction on at 32% gave the same room-gap result to one decimal place. |

Settled gaps used 20 ms windows labeled from the aligned speech reference, with a 100 ms guard around active speech. Frequency-band and weak-window results describe these recordings. Enabling dehum with the high-pass and denoise held fixed cut the 60/120/180 Hz lines by about 25/27/23 dB during the fan fixture lead-in. Applying dehum to the room fixture cut about 1.9 dB of active energy between 75 and 220 Hz, so it stays opt-in. The signal order and host parameter IDs stay fixed.

The synthetic stress probes also checked the first cleanup stages. At 30%, declick reduced the three injected sample peaks by 0.8 to 1.7 dB. On the two synthetic 47 Hz bursts, the 80 Hz high-pass lowered 35 to 65 Hz energy by about 9.3 dB, while adding deplosive at 35% changed that result by up to 0.2 dB. These probes used synthetic defects added to real speech. Factory declick and deplosive stay bypassed until recordings with actual mic blasts and clicks support a stronger default.

**What would make this wrong?** Level-matched listeners could prefer the older studio shape, hear lost word endings with the live expander, or find stronger room cleanup useful in a different room. Re-test those changes on conversational recordings and keep the human preference separate from the measured gap reduction.

## OBS Studio 33.1.0-beta1

Tested the official Windows x64 portable build. Its archive matched the published SHA-256. OBS used a workspace-local VST3 copy and its own portable profile. The VST3 scanner found SHIFIS-Vox, initialized its native filter, and opened the editor with moving meters. [OBS release](https://github.com/obsproject/obs-studio/releases/tag/33.1.0-beta1)

1. Add real BDL speech to two Media Sources and record separate dry and filtered tracks at 48 kHz stereo. In 0.1.0, set input trim to -12.6 dB and close OBS to save the scene.
2. Replace the test bundle with 0.1.1, then reopen the scene. The editor restored -12.6 dB. The recording began with that recalled state. Loading **Room noise cleanup** later showed the new profile and preserved the trim.
3. Decode the two AAC tracks. Across five aligned two-second speech windows, filtered RMS was 12.66 to 12.85 dB lower than dry, with a median of 12.72 dB. This verifies that the recalled trim affects recorded audio.

The test used separate Media Source instances and AAC tracks, so their alignment offset cannot establish plugin or monitoring latency. Physical microphones, mono, and A/V sync remain open. Steps and the sanitized local log are under build-obs.

The tested 0.1.1 VST3 binary SHA-256 is `1012896404599e17ea66cfae86932a259b90021a2a513f0fb8599afcec90cfb2`.
