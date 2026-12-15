# Speech tuning and OBS validation

## 0.1.2 feature gate

The 0.1.2 Release build and both CTest suites passed on Windows x64. Tests cover the five-second gain check at 48 kHz, its -6 dBFS suggestion, strict preset completeness, version-one stage migration, the dehum harmonic control, and visible input controls at the 745 × 540 editor minimum. Tracktion pluginval 1.0.4 passed the final VST3 at strictness 8. The binary SHA-256 is `22068ee36a2856251b956e4ad94966de73dd3bd6239433b4c7b1eba6c161b6c3`.

No A/B playback or human preference scoring ran during this feature gate. The earlier editor and cross-version recall result below belongs to 0.1.1. Live mic and mono checks, a 0.1.2 editor interaction pass, and vMix and Resolve checks remain open.

The final 0.1.2 bundle was copied into the isolated OBS Studio 33.1.0-beta1 portable profile. Its log reports successful VST3 initialization, an available editor, and a stereo recording with separate dry and filtered AAC tracks at 48 kHz. Both tracks decoded for 22 seconds. Five aligned two-second windows had filtered RMS 12.71 to 12.87 dB below the dry track, consistent with the scene's recalled -12.6 dB trim. This is a host rendering check, not a listening preference or plugin latency measurement. The OBS process used a hidden test window, so editor controls were not inspected in this run.

## Test material

The corpus contains ten 48 kHz mono fixtures. Six are clean readings from six speakers. Four apply measured room response, recorded babble, generated fan and mains hum, or synthetic click and plosive probes to real speech. The impaired mixes are controlled tests and use separately recorded or generated impairments.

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
