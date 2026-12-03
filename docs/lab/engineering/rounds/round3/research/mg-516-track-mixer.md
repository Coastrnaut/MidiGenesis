# MG-516 Track mixer: research notes

This is a Round 3 research note. Its sources are registered in docs/lab/engineering/research/sources.json and source-register.md: S485 is new, and S150 now also informs MG-516. Each source was read live on 2026-11-30 as a read-only page fetch, and the claims below are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S485 | Ableton, Live 12 manual, ch. 18 | 18.1 "The Live Mixer", 18.6 "Soloing and Cueing" | The track activator mutes. Solo mutes all other tracks; it is exclusive by default, and multiple solos are available. Each track has volume and pan. Cue and Solo in Place preview without changing the main output. | Mute and solo are monitoring controls where mute wins and solos may combine. Preview-only adjustments must stay separate from what the song and its export contain. | Exclusive solo by default (deferred to a preference). Storing preview trims in the song (rejected: monitoring would leak into exports). | `test_mixer` soloMuteTruthTable, previewMixNeverReachesSongOrExport; `test_track_mixer` |
| S150 | MIDI Association, Control Change messages | Table 3 "Control Changes and Mode Changes" | Controller 7 is Channel Volume (formerly Main Volume) and controller 10 is Pan, with LSBs 39 and 42. | MIDI volume and pan are song values stored as tick-0 CC7/CC10, so every DAW importing the MIDI sees them. | New track fields (rejected: schema change, and not visible in exported MIDI). | `test_mixer` midiVolumeAndPanAreSongValues (export round trip) |

Limitations: S485 is a vendor convention, not a usability study. No listening evidence is claimed. The original oscillator does not interpret CC7/CC10, which the mixer legend states. FluidSynth applies them, and in tests that is covered only by the substitute library and by the opt-in real check.
