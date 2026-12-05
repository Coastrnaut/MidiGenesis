# Data model: RP-183

- **Rule entry**: `rule_id` (e.g. `vl.parallel_fifths`), definition (voices, onsets, rests, ties, compound reduction,
  motion), sources (work, locator, access status), disagreements (reading A, reading B, recommendation marked
  "recommendation, engineering decides"), worked examples (note list, expected finding), hard negatives (label).
- **Note-list row** (worked examples): bar (1-based), beat (1-based, quarter notes in 4/4), voice (S/A/T/B or U/L),
  pitch (scientific name and MIDI number), duration in beats; `R` marks a rest.
- **Profile record**: name, major[12], minor[12] from C, open source and file, derivation, status (`verified-open`,
  `agreed-implementations`, `GAP`).
- **Fixture case**: `case_id`, rule or key class, texture (two-voice, chorale, pop), construction parameters, planted
  location (bar, beat, voices), expected label (`positive`, `hard_negative:<kind>`, key label).
- **Located finding (proposal)**: see contracts/finding-shape.md.

Validation: every rule entry has at least one example; every hard negative names the rule and the reason it is not a
finding; every profile value has a source or a GAP flag.
