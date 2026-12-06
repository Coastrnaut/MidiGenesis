# Research: Seeded-fault song set and answer key (MG-681)

## D1 Where the planting code lives

- Decision: a new `fault_suite.h/.cpp` in `mg::analysis`, beside MG-675's `transform_suite`, reusing its conventions
  (canonical `compositionSha256`, 1-based bars, label hashes, refusals as named errors).
- Rationale: clarification Q1 (additions to R6-018's library, never a second generator); MG-675's golden planted set
  must stay byte-identical, so its file is not edited.
- Alternatives: extending `PlantTransform` with fault values (rejected: changes the frozen transform list and seed
  file); a separate tool-only generator (rejected by Q1).

## D2 Generator language

- Decision: C++ library plus C++ test tool, `--write` regenerates the committed files.
- Rationale: owner rule 2026-12-04 (tooling is C++ and CMake; Python only in scripts/experiments). Reversible.

## D3 Class definitions (frozen in tests/r6/faults/README.md)

- `wrong_chord_tone`: on one unlocked, non-drum, non-bass pitched track, every unlocked note starting in one bar whose
  pitch class belongs to the chord sounding at its onset moves by one semitone (seeded direction, the other one if
  that is still a chord tone) to a non-chord tone. Needs at least one such note.
- `register_collision`: in a 2-bar window, every unlocked note of one non-bass pitched track that starts in the window
  moves down by the smallest whole number of octaves (at least one) that puts it at or below the highest bass note
  sounding in the window (the bass track: role Bass, else the lowest-mean pitched track). Needs a bass note in the
  window and a target note that can move without going below MIDI 0.
- `broken_section_count`: one unlocked section of at least 2 bars loses its last bar: `bars - 1`, and every note that
  starts in that bar is removed (all tracks); nothing is shifted. Refused when that bar holds a locked note.
- `tempo_drift`: over one section of at least 2 bars with no tempo event strictly inside it, the tempo at bar k
  (0-based) of the section becomes `base * 100n / (100n + d * 12 (k + 1))` microseconds per quarter (n = section bars,
  d = +1 faster or -1 slower, seeded): a steady drift of 12 % across the section; at the section end the input tempo
  is set again.
- `recurrence_over_ceiling`: on the top voice (Lead first, as R6-018), one bar with at least 4 note onsets is copied
  exactly over the following 3 bars (their notes on that track removed). The test tool records exact recurrence
  (MG-671, `mg.campaign_guards.v1`) before and after; ceiling = before; requires after > before.

## D4 Seeds

- Decision: seed = 6810000 + 100 * song number + class index (song number 1..24 from `main-NN`, class index 0..4 in
  the frozen order). The rule and every seed are written into the answer key.
- Rationale: fixed before any consumer runs, independent of results, no seed search.

## D5 Fault songs not committed

- Decision: like MG-675, the fault songs are pinned by canonical hash and SMF sha256 in the manifest and regenerated
  byte for byte; `--midi-out DIR` writes them for experiment runs.

## D6 Verification independence

- Decision: `verifyFault` reads the label only: it applies removed, moved and added notes, tempo sets and section
  changes to a copy of the input, compares per-track note multisets, sections, tempos and chords with the output, then
  checks the class relation from the label's params and the input (for example the chord at each moved note's onset,
  the bass range in the window).
