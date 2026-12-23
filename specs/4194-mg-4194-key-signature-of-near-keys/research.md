# Research: MG-4194

## R1 The rule for scales without an exact signature

- Decision: after the church modes, a scale whose interval list holds 3 and not 4 is written with the root's minor
  signature (`majorSf(tonic + 3)`, minor flag); every other scale with the root's major signature.
- Rationale: AC-1 ("the major or minor key with the same third and root"). It reads the interval list
  (src/theory/scales_chords.cpp:12-34), so a scale added later follows it without a name list.
- Result per scale: minor third only: minor, aeolian, harmonic_minor, melodic_minor (already minor), dorian, phrygian,
  locrian (modes, F3-03), hungarian_minor, minor_pentatonic, blues, hirajoshi, octatonic_wh (these five change). Major
  third: major, ionian, lydian, mixolydian (modes), phrygian_dominant, lydian_dominant, major_pentatonic, whole_tone
  (unchanged). Both or neither: chromatic, octatonic_hw, in_sen (unchanged, major).
- Alternatives: a name list of the reported scales (misses hungarian_minor and the others); changing the church modes
  too (removes notes of the mode from the signature; F3-03 keeps them).

## R2 Files written before the change

- Decision: the reader (src/midi/smf.cpp:846) matches each "mg:key" text with the signature written at its tick. It
  queues each text under the signature of the new rule and, when it differs, under the signature of the rule before
  this change, and skips a text already used.
- Rationale: an older file holds three sharps beside "mg:key A minor_pentatonic"; without the second queue the exact
  key would be lost on import (FR-006).
- Alternatives: a new export version 4 (all callers and records would change for five scales).

## R3 Files that change (AC-3)

- Searched at f3f04ea67e: every committed .mid file (587, holdout folders not searched), every committed .mgchart KEY
  line (all heptatonic) and every test, resource and fixture text for the five scale names. No committed golden holds a
  key in the five scales; the preset hashes (tests/cli/expected/presets_unchanged_mg3743) use none of them (the only
  non-church default key outside major and minor is harmonic_minor). Expected changed files: none besides this
  feature's own sources, tests and docs. The run from the combined drop confirms it (T008).
- Recorded runs reproduce with their frozen binaries; this id changes the current writer only.
