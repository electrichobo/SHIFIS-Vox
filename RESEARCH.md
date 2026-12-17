# Audio and host research

## Host targets

Start with a Windows x64 VST3 audio effect and a native editor opened by the host. This format covers the three target applications when OBS has its VST3 filter. Keep the DSP independent of the SDK so host changes do not require changes to the audio chain.

| Host | What the vendor documents | First test |
| --- | --- | --- |
| OBS Studio | The built-in VST 2.x filter cannot open VST3. The [33.1.0-beta1 release](https://github.com/obsproject/obs-studio/releases/tag/33.1.0-beta1) introduces a separate VST3 filter. The stable release endpoint showed 33.0.3 on December 14, 2026. [VST 2.x filter docs](https://obsproject.com/kb/vst-2-x-plugin-filter), [33.0.3 release](https://github.com/obsproject/obs-studio/releases/tag/33.0.3) | Add the VST3 audio filter to a microphone, open its editor, save and reload the scene, then measure lip sync. Use a beta or later build with the VST3 filter for this test. |
| vMix | vMix 30 documents 64-bit VST3 plug-ins on inputs and buses. List inputs route through an audio bus to use plug-ins. [vMix Audio Plugins](https://docs.vmix.com/help30/AudioPlugins.html) | Insert it on a mic input, open Show Editor, and reopen a saved production. Check whether built-in processing is also active. |
| DaVinci Resolve | Fairlight loads third-party VST plug-ins. The 21.1 manual shows VST3 search paths under Audio Plugins preferences. [Fairlight overview](https://www.blackmagicdesign.com/products/davinciresolve/fairlight), [Resolve 21.1 manual, p. 104](https://documents.blackmagicdesign.com/UserManuals/DaVinciResolveReferenceManual.pdf?_v=1783666810000#page=104) | Confirm scan, mono and stereo track insert, automation, project recall, and offline export. |

The table describes host support for the format. The [validation report](VALIDATION.md) records the portable Windows x64 OBS test, which used a Media Source and stereo recording. Live microphone and lip-sync tests remain open. The current Steinberg SDK uses the MIT license. UI frameworks and other bundled dependencies have their own terms. [Steinberg VST3 SDK](https://github.com/steinbergmedia/vst3sdk#license--usage-guidelines)

## Signal chain to test

The fixed order below matches the DSP. It is a low-latency working order, not a universal optimum. The alpha processes plosives before the high-pass filter so the detector sees the full low band. It uses causal impulse attenuation, two-band denoising, and room-tail attenuation. CEDAR's restoration guidance supports repairing impulses before broadband noise reduction. Tune with speech from different voices, microphones, and rooms. Set microphone gain at the interface first if the incoming waveform is already clipped. Mic placement and a pop filter can reduce room reflections and plosives before they reach the plug-in. [CEDAR restoration manual](https://support.cedaraudio.com/downloads/manual_seriesx.pdf) · [Shure recording techniques](https://www.shure.com/en-US/docs/education/Microphone-Techniques-for-Recording)

| Order | Stage | Starting point and reason |
| --- | --- | --- |
| 1 | Input trim | Use pre-trim and post-trim sample-peak readings. Aim around -6 dBFS on emphatic speech. Leave trim steady during a take so noise and dynamics thresholds stay meaningful. |
| 2 | Declick | Try a short prediction-error detector with tightly bounded interpolation for isolated impulses. Compare placement before and after the high-pass. Filtering a click first can spread its energy across neighboring samples. Protect stops, lip smacks that belong to the performance, and keyboard transients that overlap speech. [Godsill and Rayner on impulsive noise](https://www.jstor.org/stable/4355927) |
| 3 | Deplosive | Reduce short low-frequency bursts before the high-pass filter spreads or hides the detector's evidence. Keep the reduction limited so ordinary vowels retain their weight. |
| 4 | High-pass | Start at 75 Hz with a 12 dB/octave slope. Compare 60, 75, and 90 Hz on the sample corpus. A higher cutoff can remove the body of a voice. [Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/) |
| 5 | Dehum | Use narrow 50 or 60 Hz notches and only the harmonics the recording needs. Apply before broadband denoising to keep strong tonal interference out of the noise estimate. Expose the frequency and harmonic count. |
| 6 | Denoise | Prototype local spectral attenuation with a noise estimate and smoothed gain. Start at 3 to 6 dB maximum reduction on steady fan noise. Measure processing delay and listen for watery consonants as suppression increases. A 512-sample window at 48 kHz spans 10.7 ms. Actual delay depends on overlap, scheduling, and lookahead. [Martin on minimum-statistics noise estimation](https://www.iks.rwth-aachen.de/en/publications/publications-detail//martin01c/), [Speex preprocessor](https://www.speex.org/docs/api/speex-api-reference/group__SpeexPreprocessState.html) |
| 7 | De-reverb | Evaluate conservative late-tail suppression in a shared short-time Fourier transform, then compare against a small online weighted prediction error prototype. Estimate and attenuate late reflections. Keep bypass as the clean-source default. Room noise, changing mic positions, single-channel recordings, and weak speech can cause estimation errors. The WPE research is a reference for evaluation. [NTT linear-prediction research](https://ntt-review.jp/archive/ntttechnical.php?contents=ntr201107ra3.html), [NARA-WPE reference implementation](https://github.com/fgnt/nara_wpe) |
| 8 | Gate or expander | Default to downward expansion around 1.5:1 to 2:1 with a 6 to 12 dB range, a threshold just above the measured room floor, and a release around 150 ms. Use a short opening time and a hold control. Listen for missing word endings and room-tone pumping. |
| 9 | Corrective EQ | Use small cuts for specific resonances ahead of the dynamics detectors. A broad 1 to 3 dB cut near 200 to 350 Hz is a starting sweep for muddy proximity effect. Leave it flat if the mic and voice already balance well. |
| 10 | De-esser | Start the detector sweep around 5 to 8 kHz and limit reduction to roughly 2 to 4 dB. Compare split-band attenuation against full-band gain reduction. Tune on actual S, SH, and T sounds. |
| 11 | Compressor | Start near 2:1 with a soft knee, approximately 10 to 25 ms attack and 80 to 180 ms release. Adjust threshold for about 2 to 5 dB of gain reduction on emphatic speech. Judge the result at matched output loudness. [Giannoulis, Massberg and Reiss](https://eecs.qmul.ac.uk/~josh/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf) |
| 12 | Tonal EQ | Start flat. Try small presence or shelf moves only when the voice calls for them. Allow up to ten enabled points with frequency, gain, Q, and a keyboard-editable control for each point. Place after compression so tonal changes leave the compressor threshold behavior predictable. [Audio EQ Cookbook](https://www.w3.org/TR/audio-eq-cookbook/) |
| 13 | Output trim and limiter | Place output trim ahead of the final ceiling. A causal sample limiter can catch sample peaks in Live mode, with an initial -2 or -3 dBFS ceiling. A true-peak mode needs measured interpolation and enough lookahead for gain reduction. Label the meter and ceiling in dBFS or dBTP as implemented. [ITU-R BS.1770-5](https://www.itu.int/rec/R-REC-BS.1770-5-202311-I/en) |
| 14 | Loudness and peak meter | Read after the limiter. Validate momentary, short-term, integrated loudness and true peak against published test signals before claiming standards conformance. Let the output pass when the meter is disabled. [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf), [EBU loudness tests](https://tech.ebu.ch/loudness/) |

Compare declick placement and the order of denoise and room-tail reduction on the same damaged clips. Test the de-esser after compression or tonal EQ if a brightened sample becomes more sibilant. Both placements can work, so retain the fixed order until a repeatable result justifies a change. [iZotope on de-esser placement](https://www.izotope.com/en/learn/the-dos-and-donts-of-de-essing.html)

## Register starting points

Speaking pitch does not determine vocal-tract resonances, sibilance, microphone response, or room noise. The low, middle, and high register factory starts therefore change only the high-pass cutoff to 60, 75, and 90 Hz. They leave corrective and tonal EQ flat and restoration and dynamics bypassed. These cutoffs are conservative candidates to check on samples, not measured optima. Adjust a profile if its cutoff removes body or leaves rumble. Set compression from gain reduction on the recording, and de-essing from actual S and SH sounds. [Speech source-filter theory](https://www.mq.edu.au/faculty-of-medicine-health-and-human-sciences/departments-and-schools/department-of-linguistics/our-research/phonetics-and-phonology/speech/acoustics/acoustic-theory-of-speech-production/source-filter-theory) · [Shure vocal guidance](https://help.shure.com/en-US/insights/how-to-record-and-mix-vocals) · [Speaking-pitch study](https://pubmed.ncbi.nlm.nih.gov/27370073/)

| Control | Low register start | Middle register start | High register start |
| --- | --- | --- | --- |
| Input trim | Keep the operator's gain-check value | Same | Same |
| High-pass | 60 Hz, on | 75 Hz, on | 90 Hz, on |
| Dehum, declick, deplosive, denoise, room-tail reduction | Off until the defect is present | Same | Same |
| Expander, corrective EQ, de-esser, compressor, ten-band EQ | Off or flat until the recording calls for them | Same | Same |
| Output trim and sample limiter | 0 dB trim, -1.5 dBFS ceiling | Same | Same |

For a polished close microphone, the separate **Close-mic studio** profile adds gentle compression and limited de-essing. **Live broadcast** adds a restrained expander. Those are use-case profiles, not pitch corrections. Thresholds and reduction must be checked on the recording after input trim.

## Candidate profiles and latency

- **Clean Studio** starts with a gentle high-pass and compression. Leave restoration and corrective EQ bypassed.
- **Live Broadcast** uses gentle expansion, light de-essing, and peak protection. Favor a dry-path-aligned bypass and aim for zero added samples with frame-based processors disabled. Host buffering still adds delay.
- **Podcast Voice** starts from Clean Studio with light tonal shaping. Apple advises approximately -16 LKFS (±1 dB) and a true-peak maximum of -1 dB for Apple Podcasts Connect subscriber audio. EBU R 128 uses -23 LUFS for program loudness. These are delivery references for the final program mix. [Apple Podcasts audio requirements](https://podcasters.apple.com/support/893-audio-requirements), [EBU loudness guidance](https://tech.ebu.ch/loudness/)
- **Noisy Room** enables moderate denoise once validated. Leave de-reverb off until the operator has compared it against bypass on that room.

Measure Live mode and restoration mode separately. Preallocate audio buffers and align the dry path to the delayed path when a processor has latency. Keep reported latency stable while toggling modules within a mode. Check mono and linked stereo at 44.1, 48, and 96 kHz, with irregular block sizes and several instances. Record real-time processing time with the editor open and closed. Treat measured CPU, host compensation, and end-to-end sync as separate results.

## Missing or unproven elements

| Element | Effect on the product | Candidate decision |
| --- | --- | --- |
| True-peak measurement and standards vectors | A sample ceiling can miss peaks between samples, especially after encoding. The current integrated LUFS value is an estimate. | Validate against published signals before claiming BS.1770 or EBU conformance. Keep sample-peak and estimate labels in the meantime. [ITU-R BS.1770-5](https://www.itu.int/rec/R-REC-BS.1770-5-202311-I/en) · [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf) |
| Overlapping-speech de-reverb | The current causal room-tail stage works mainly in gaps. Early reflections under words may remain. | Test untreated-room samples. Improve the algorithm only if measured and heard results justify its CPU or latency cost; otherwise keep the narrow help text. |
| Expander hold and knee | Hold can prevent chatter around word endings; a knee can soften transitions. Both add parameters and state-migration work. | Add hold first if samples show chopping or pumping. Keep the gentle expander as the default. [Shure DP11EQ guide](https://pubs.shure.com/view/guide/DP11EQ/en-US.pdf) |
| True-peak limiting or lookahead | A tighter encoded peak ceiling may require delay and more work per sample. | Keep the zero-buffer sample limiter for live use until a measured inter-sample defect warrants another mode. Report any added latency to the host. |
| Built-in loudness-matched monitor | This could speed tuning, but a level-matched external pack already supports the planned bulk comparison. | Add only if operators cannot make reliable comparisons with the external pack. |
| Full-program delivery target | Voice insert loudness does not equal final-program loudness after music, effects, host routing, and encoding. | State delivery targets as host/export checks, not automatic voice-preset values. [EBU R 128](https://tech.ebu.ch/publications/r128/) |

The Release benchmark put the fully enabled synthetic chain at about 1.3% of one core on the current test machine. Active dynamics use exact per-sample power functions. Their measured cost is small enough that an approximation would introduce sound risk without a demonstrated resource need; multi-instance worst-callback timing is still required.

## Advisory review

These six prompts simulate the requested perspectives. They represent review roles and carry no claims of human participation or credentials.

| Perspective | Question for the first release |
| --- | --- |
| Supporter | Can a new user get clean speech from one insert and one preset before touching the detailed controls? |
| Skeptic | Does a single chain offer enough benefit over the host's own filters once setup time and CPU are counted? |
| Twenty-year broadcast perspective | Does the chain preserve low voices and quiet word endings through a full session? Does a production reopen with the same sound? |
| Blunt reviewer | At matched loudness, can listeners hear fewer artifacts and a clearer voice? What fails on a laptop mic? |
| Unconventional reviewer | Would a short gain-check workflow and a level-matched dry monitor help more than another automatic processor? |
| Reviewer with nothing at stake | Which module would we remove from a factory preset after hearing its isolated difference signal? |

## What would make this wrong?

| Decision | Evidence that would change it |
| --- | --- |
| VST3 for all three hosts | The target OBS deployment must stay on 33.0, or a scan, saved-scene recall, or live sync issue blocks newer OBS. Verify before promising a production-compatible deployment. |
| Gentle restoration by default | Blind, level-matched listeners consistently prefer stronger processing across multiple mics and rooms. Update only the affected profiles. |
| Zero added samples in Live mode | The low-latency limiter produces unacceptable distortion or unhandled peaks. Measure the smallest acceptable lookahead and verify host sync before adopting it. |
| Fixed stage order | Repeatable listening tests find a material gain, such as less sibilance or fewer damaged consonants, in a revised order. Re-test saved settings and meter behavior before changing it. |
| Treat the vMix sample pass as proof of plug-in processing | A changed input or bus gain could explain the level difference. Repeat with the same AudioFile and route, switching only the host plug-in checkbox; then check the saved trim and the resulting WAV levels. The December 16 scratch pass met this check. |
| Treat the December 17 vMix stereo and input passes as proof of routing | A hidden Master insert or channel fold-down could explain the result. Bypass Master while comparing the input insert, then compare left and right separately against their host-bypassed captures. Both channels changed by about 12 dB and stayed distinct. Recheck with a real stereo microphone pair before claiming stereo imaging quality. |
| Treat vMix on/off shortcuts as parameter automation | Plug-in bypass can change while timed parameter values cannot. The vMix 29 shortcut reference documents plug-in on/off/show actions but no per-parameter value command or lane. Keep timed parameter automation unverified unless a supported host path and rendered curve are demonstrated. |
| Tune factory profiles from the provisional listening set | The Open Yap preview is lossy and bandwidth-limited; the OSF clip joins six sentences with artificial gaps and unknown device processing. Review content and use the three clips only for exploratory scores until independent, suitable recordings support the same finding. The blinded pack keeps them separate. |
| Treat Alba or DiPCo as the missing full-band untreated-room fixture | Alba is 48 kHz but was recorded in a hemi-anechoic chamber; DiPCo contains real room conversation but is 16 kHz. Use Alba to locate natural consonants only after listening, and DiPCo to judge room behavior below its bandwidth limit. Neither alone closes both corpus gaps. [Alba](https://datashare.ed.ac.uk/items/f2e64e60-d516-4057-86d4-625983136cbd) · [DiPCo](https://zenodo.org/records/8122551) |
| Treat the host-free eight-instance timing probe as proof of dropout-free operation | Windows scheduling or a host callback may produce rare deadline misses. The first two-run sweep had isolated worst callbacks above the 96 kHz small-buffer windows in one run. Measure repeated callbacks in OBS, vMix, or Resolve with the editor open and closed, and record actual dropouts and round-trip delay before claiming a safe host setting. |
| Treat the current-editor internal ZIP as a public release | The VST3 binary and manifest are present, but JUCE distribution terms, notices, signing, and clean-install behavior have not been settled. Keep the ZIP private until the package gate is complete. |
| Treat the static offline audit as proof of zero network activity | A dependency could load code dynamically or a host interaction could trigger traffic outside the inspected direct imports. Capture an isolated-host network trace during scan, editor use, preset load, and processing before the release claim. |
| Treat the private ZIP as installable on clean Windows | The VST3 DLL imports the Visual C++ runtime, which may be absent on a clean machine. Test a clean install or supply the matching redistributable in the chosen installer. |
| Treat the isolated test-EXE pass as cross-system proof | The full EXE path was exercised in a local scratch directory, but UAC, the standard VST3 folder, Installed apps removal, and each host's scanner may behave differently on another machine. Test those steps on a clean 64-bit Windows system and compare the loaded VST3 hash. |
