# MG-501 Loop region audition: research notes

Round 3 research note. One new source (S884) informs MG-501; it is recorded in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S884 | Steinberg, WaveLab Cast 2 help: Pre-Roll and Post-Roll | Pre-Roll and Post-Roll | Playback can start a set time before a point or range and continue a set time after it. | Selected bars plus whole bars of lead-in/out, looped as one window, let a passage be judged in context; bars keep the grid across tempo changes. | Seconds-based roll (rejected); selected bars only (rejected). | `core.loop_region`, `test_loop_region_audition` |

Decisions without an external source:

- Seconds come from the same tick conversion the transport and bar-step commands use, so loop bounds coincide with the
  playhead's bar lines.
- Looping never reloads or re-renders material; changing only the loop range is checked with render/load counters and
  the PCM fingerprint.
- Loops are session state; they are not saved with the project.

Limitations:

- Logical playback only; listening to loops on speakers is owner-pending.
- The external MIDI output path does not loop (refused with a reason).
