# MG-514 Instrument preview selector: research notes

This is a Round 3 research note. Its sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S482 and S483). Each source was read live on 2026-11-30 as a read-only page fetch, and the claims below are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S483 | FluidSynth API, SoundFont Management | Detailed Description; `fluid_synth_sfload` | Nothing sounds until a SoundFont is loaded. Loading rejects defective files and returns an ID or a failure. | An explicit FluidSynth choice with no usable, approved SoundFont must fall back visibly to the built-in oscillator, naming the cause, rather than fail playback. | Fail playback (rejected). A silent automatic fallback (rejected: the change in sound would be unexplained). | `test_fluidsynth_loader` explicitFluidSynthFallsBackVisibly; `test_instrument_source` decisionTable |
| S482 | FluidSynth API, MIDI Channel Messages | `fluid_synth_program_change`, `fluid_synth_cc`, all-notes/sounds-off | The program is selected per channel, and controllers are per channel. All-notes-off releases voices and all-sounds-off cuts them. | The source choice changes only how the existing channel/program data is voiced. It never changes the score. | A per-track source (rejected for now: one synth per render). | `test_instrument_preview` sourceSelectorRightsAndVisibleFallback |

Rights: SoundFont licenses are shown only from the musician's recorded approvals (MG-294 manifest: license, approver, SHA-256). Nothing is inferred and no legal-clearance claim is made. Nothing is downloaded or bundled.

Limitations: these are API documents, not usability studies. Tests use an original substitute library and a synthetic SoundFont header. Real FluidSynth with a real SoundFont stays an opt-in owner check (`real_fluidsynth.render`).
