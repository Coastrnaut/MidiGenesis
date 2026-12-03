# MG-500 A/B playback: research notes

Round 3 research note. One new source (S883) and four registered sources (S038, S151, S480, S604) inform MG-500; all
are recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S883 | ITU-R BS.1770-5 | Record page (title, version) | Algorithms to measure programme loudness and true peak. | Identical gains on both sides instead of per-side loudness normalization keep note-driven level differences audible. | Normalize each side (rejected for now). | `core.ab_audition` identical settings |
| S038 | ITU-R BS.1116 | Record page | In-force method for detecting small audio impairments. | Careful comparison context: same material position, same settings. | Free listening (not a method). | `test_ab_audition` same-position switch |
| S480 | Qt QAudioSink | stop/suspend | stop releases the system resource and buffers. | Switching stops the old side first, so none of its audio remains. | Crossfade (rejected: two sounds). | event order Stopped before Played |
| S151, S604 | MIDI 1.0 messages; midiOutReset | Channel mode messages; reset | Note-offs and all-notes-off end sounding notes. | External switch sends the safe reset before the other side. | Rely on device (rejected). | `test_ab_audition` external slot |

Limitations:

- Logical playback and the mock MIDI output only; listening on speakers or a hardware synthesizer is owner-pending.
- The controller is not wired into the studio window yet; the host supplies transport, mix and backend.
