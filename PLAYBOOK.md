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

## Console direction

The editor takes its cues from a broadcast control room. Energy 2, rhythm 2, motion 1.

- Matte green-black panels give long live sessions low glare. Amber discriminates meter readings and the selected EQ point against the neutral plate.
- A pair of peak meters sits above the stage strip so the operator can check levels from any stage.
- Physical-style knobs and visible value fields support both quick changes and precise entries. The numbered EQ graph uses the same DSP response as the processor. Controls remain available for keyboard editing.
- A plain text name identifies the product while the identity is in development. Meters animate in response to input.

Use the requested ADHD, Humanizer, and Antislop skills when updating the docs and editor. Apply Antislop's design, interaction, and accessibility checks with evidence from an actual host before release.
