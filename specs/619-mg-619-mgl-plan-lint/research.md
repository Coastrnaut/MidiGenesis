# Research: MGL plan lint (MG-619)

Sources: lab measurements only (no new external sources; S1180-S1189 not needed).

## R1 Gate range source
- Decision: read the range from `theory::defaultInstrumentFor(role)` through one helper, exactly as
  `analysis::hardGate` does today.
- Rationale: lab songs2 NOTES "Compiler and gate errors hit" item 3 and P0 R1 show the gate uses the role's default
  instrument range regardless of PROGRAM/REGISTER (bass 28..67, arpeggio 48..96, lead/pad 36..96).
- Alternatives: a lint-owned table (duplicates the gate, rejected); PROGRAM-aware ranges (that is MG-618's change;
  lint follows it through the helper once merged).

## R2 Engine register minimum
- Decision: probe the engine through `GeneratorRegistry::run` with the catalogue fixture input, the track's role and
  register; a refusal whose code contains `infeasible` and whose message mentions the register/semitones is an error;
  the minimum is found by widening the span by one semitone from the register's low end (cap 60).
- Rationale: the minimums are private constants in ten generator files (24 for groove/canon/accompaniment/rhythm
  grammar/arpeggio extensions, 15 for bass interaction, 12 for several others); probing reuses the engine's own check
  and stays correct when MG-? (EP-15) changes them.
- Alternatives: a copied table keyed by id prefix (drifts, rejected).

## R3 Sustained harmony part
- Decision (revised during implementation, see measured values): role in {pad, strings, chords, piano, guitar, other},
  engine cell, probed **mean polyphony** (total note time over the probe span) at least `kSustainedPolyphony` = 0.75 in
  its register; band overlap when registers overlap by more than half of the narrower register in a section where both
  play. The first design used mean note length >= 1.5 quarters; the measurement below showed it cannot separate the
  colliding P0 comping engines from `comp_ostinato`, so it was replaced.
- Evidence: P0 R1 collisions came from KEYS (piano, `comp_broken`) vs PAD (`pad_evolving_sparse`) in track 2 and KEYS
  (`comp_comping`) vs STRINGS (`pad_voice_led`) in track 4 (0.29-0.31); the final track 1 keeps PAD (`pad_voice_led`)
  and CHORDS (`comp_ostinato`) in one band at 0.07 collisions. Measured values below.

## R4 Theme arithmetic
- Decision: themes are measured in the meter in force at each section; a theme fits the loop when the longer of theme
  length and loop length is a multiple of the shorter; sections must hold a whole number of theme cycles; strong beats
  are beat 1, and beat 3 in 4/4 (as `docs/lab/songs/fit.py`); chord pitch classes come from the product's harmony
  realization (extensions included).
- Evidence: P0 phrases are 8 bars over 4-bar loops and are clean; songs2 build.py checks equality, which this relaxes
  to multiples because P0's 8-bar phrases are intended.

## R5 Channel budget and duplicate names
- Decision: reuse `assignChannels` to find the first melodic track without a channel; compute duplicates per
  namespace (sections, harmonies, themes+phrases, tracks) to add the first declaration's line and a rename hint.
- Evidence: P1a Q1 `mgl.sem.duplicate_name` x7, Q3 `mgl.arr.too_many_tracks`.

## Measured probe values (2026-12-03)

`mg_core_tests mgl_lint_check --probe <engine> <role> <low> <high> ...` (Release build, catalogue fixture input,
probe seed 619; log in `.autonomy/evidence/MG-619/engine-probe.log`):

| engine | role | register | mean note length (quarters) | mean polyphony | P0 outcome |
|---|---|---|---|---|---|
| pad_voice_led | pad | 47..64 | 4.000 | 4.000 | pad in every P0 track |
| pad_evolving_sparse | pad | 47..64 | 3.730 | 4.312 | pad in track 2 |
| comp_broken | piano | 47..64 | 0.479 | 0.958 | collided with the pad, 0.29 |
| comp_comping | piano | 47..64 | 0.362 | 1.359 | collided with the strings, 0.31 |
| comp_ostinato | chords | 45..64 | 0.458 | 0.573 | shared the pad's band at 0.07 (accepted) |
| gv_ghost_variation | piano | 41..65 | 0.265 | 0.901 | (round 0: refused below 24 semitones) |
| gv_ghost_variation | piano | 47..64 | - | - | refused: `[groove.infeasible] the register is narrower than 24 semitones`; minimum span found 24 |
| arp_evolving | arpeggio | 72..96 | 0.175 | 0.700 | not a harmony role |
| bass_octave | bass | 28..42 | 0.469 | 0.938 | not a harmony role |

Mean note length does not separate comp_broken (0.48) from comp_ostinato (0.46); mean polyphony does (0.96 and 1.36 vs
0.57). The threshold 0.75 sits between them. Limitation: one fixture context (D minor, 8 bars, 128 BPM); an engine's
polyphony can vary with parameters and density; the rule is a warning.

## Limitations
- Plans with PICKUP: theme bar arithmetic measures from the theme's first note, not from the pickup offset.
- Strong-beat findings are reported once per theme note (the first chord it clashes with), to keep the report short.
- The gate range follows today's role-only gate (R1); MG-618 will change it.
