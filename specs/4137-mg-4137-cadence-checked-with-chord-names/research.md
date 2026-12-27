# Research: MG-4137

## R1 Where the goal is skipped (fault confirmed on fb5dd0b012)
- src/mgl/harmony.cpp:252 skips unless both chords are numerals; l.253-254 classify the strings.
- src/mgl/direction_effects.cpp:296-297 `realised = arrival.same; confirmed = realised && approach.same`; the cadence
  type never enters; l.372 prints ": as planned".
- Decision: one reading function used by both. Rationale: the ledger asks for "the same finding" in both places.
  Alternative: a second classifier in effects (rejected: two rules drift).

## R2 How a chord name becomes a degree
- Decision: `romanOfChord(chord, key)`: rel = (root - tonic) mod 12; the key's scale is chosen exactly as
  `romanToChord` chooses it (src/theory/harmony.cpp:74-80: minor family -> natural minor, other heptatonic modes -> their
  intervals, else major); degree = index of rel in the scale + 1, accidental 0, quality = the chord's quality symbol.
  In a minor key rel 11 with dim, dim7 or m7b5 is degree 7 (the mirror of l.87-88). Off-scale roots -> no reading.
- Rationale: the inverse of the existing numeral realiser, so a name and the numeral it realises read the same.
- Alternatives: `romanFor` in checkers_harmony.cpp:55 (uses its own quality names "maj/min/hdim7" and only some
  qualities) and mutation_catalog.cpp:547 (local key type) - rejected, different key models.

## R3 Classifying on degrees
- Decision: `classifyCadence(const RomanChord&, const RomanChord&)` holds today's rule (l.104-110) unchanged; the string
  overload parses and delegates. Numeral results are therefore identical (FR-006).

## R4 Effects for a goal it cannot compare
- Decision (lead ruling 2026-12-22): with names the mismatch is a warning, so the plan compiles and effects lists the
  finding and names the goal missed; numerals stay an error (clarification 1). For a compiled
  plan, effects reads the goal from the cadence evidence (approach/arrival text as written and the evidence key
  "C major", src/mgl/compiler.cpp:1526-1530) with the same reading. States: met, missed (names; the reason is the mismatch text), not_checked with the reason (chord off the key, no key, no chord before it in its section).
  ": as planned" only when goal = met and both chords are heard as planned.
- Note: a cadence with no approach chord in its section was "as planned" from the arrival alone; it is now named
  "goal not checked (no chord before it in its section)". Honest by FR-003; reported as a visible change.

## R5 Committed plans (AC-4)
- 21 tracked .mgl plans contain CADENCE (git ls-files; 14 tracked test paths contain "holdout", so the test lists the
  plans explicitly and never globs). The named ones (mg1723/grammar_2, mg3812/anchors, boundary_melody/cadence_end,
  boundary_transitions/cadence_end) read as their goals: G-C authentic, A-Dm authentic (D minor), F-G half, G-C authentic.
- Notes: the compiler is not touched. The test compiles each plan and compares a hash of its notes with hashes made by
  the read-only drop build-proto-37b6567bed (pre-change compiler) and recorded in the test.
- The 28 plans research counted are in the owner's song folders, not opened here (FAULT-BRIEF: no Music folders).
