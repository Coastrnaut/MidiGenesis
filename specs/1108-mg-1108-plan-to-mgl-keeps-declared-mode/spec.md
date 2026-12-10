# Feature Specification: Plan-to-MGL realisation keeps the declared mode

**Feature Branch**: `round8/mg-1054-1058-findings` (MG-1108 taken on this branch by the lead's instruction)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1108 FB-028 (Round 8 G16). The plan-to-MGL realisation (`viaMgl` in
src/evolution/comparative_benchmark.cpp, through ai::planToJson, mgl::migrateJson and mgl::compile) keeps the declared
mode; the raised degree appears only where the plan asks for it. Evidence: E57, prompt P001, seed 2026, arms A1 and A2
declare D minor but sound F# above F (MG-889 trace, specs/889-.../trace.md). Acceptance (findings-backlog FB-028):
`cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and
notes-only keys read D minor.

## Located cause

Reproduced on this branch's Release build (`studio lab arm --arm A2`, P001, seed 2026, `--out`): all the F# of A2
comes from the PAD track (16.4% of its sounding time, at the four-bar swells), none from PIANO, LEAD or BASS. The plan
for P001 has no section harmony, so the MGL document has no HARMONY and the compiled score has no chords. The PAD
track's engine `ambient_texture` (`generateAmbience`, src/generators/math_engines.cpp) builds every swell from the
chord root, or from the key tonic when no chord sounds, as the fixed intervals 0, 7 and 16 semitones: a major tenth
whatever the chord quality or the key's mode. In D minor without chords that is D, A and F#. The A0 arm (composeSong)
is not affected on this prompt because its pad register drops the tenth.

## Clarifications

### Session 2026-12-10

- Q: Where is the fix made: in the plan-to-MGL conversion (add a harmony) or in the engine that sounds the raised
  third? → A: In the engine. The conversion already carries the declared key and mode (MGL `KEY D minor`); the raised
  third is written by `ambient_texture`'s swell, which ignores chord quality and mode, so it also affects any MGL plan
  using that engine in a minor key. Adding a harmony in the conversion would change every plan-to-MGL score.
- Q: Which third does a swell use? → A: The third of the sounding chord when it has one (major third first, then
  minor third, matching the old interval where both exist); otherwise the key scale's third above the swell root
  (major third if the scale contains it above that root, else minor third); otherwise the swell has no third.
- Q: Must existing major-key output stay byte-identical? → A: Yes. A major chord or a major key gives the same 16
  semitones as before, so only swells over minor (or diminished, or third-less) chords and minor-mode keys change.
- Q: How are changed golden hashes handled? → A: Any committed hash or fixture that changes is regenerated in this
  feature and listed at implement (old and new values in the commit and tasks.md), following the MG-1054 rule.
- Q: Do the A0 arm and the frozen MG-286 report change? → A: The A0 composition for P001 does not change (its pad
  register drops the tenth); any A0 replay cell that changes is reported by `cli.r6_studio_lab_commands` and the
  replay tests and listed as above, never silently edited.
- Q: If the F# is gone but the notes-only estimate still reads D major (the FB-029 third-poor case), is the estimator
  changed here? → A: No. The estimator is FB-029's scope; this feature then does not claim SC-001's estimate part and
  reports the result to the lead with the measured shares, instead of tuning the estimator or the test threshold.
- Q: Are other engines with fixed major intervals audited here? → A: Only engines that sound in the P001 A1/A2
  realisation are in scope (PAD, PIANO, LEAD, BASS, measured per track); other engines found with a fixed major third
  are listed in the implement notes as follow-ups, not changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A minor-key plan realised through MGL sounds in its declared mode (Priority: P1)

A researcher runs arm A2 (plan realised through MGL) and arm A1 (A2 plus refinement) for P001, which declares D minor.
The realised notes stay in D minor: no raised third that the plan did not ask for.

**Why this priority**: E57 counts these as mode misses; the paper's key checks need the realisation to keep the
declared mode.

**Independent Test**: `cli.r6_lab_arm_minor_mode` runs `studio lab arm --key-report` for A1 and A2 on P001 seed 2026.

**Acceptance Scenarios**:

1. **Given** P001 (D minor, ambient, 66 BPM) and seed 2026, **When** arm A2 runs with `--key-report`, **Then** the
   F# share of the pitch-class histogram is below 0.01, the declared and stored keys read D minor and the notes-only
   estimate reads D minor.
2. **Given** the same prompt and seed, **When** arm A1 runs, **Then** the same three conditions hold.
3. **Given** either arm, **When** it runs twice, **Then** the two outputs are byte-identical.

### User Story 2 - The ambient swell follows chord quality and mode (Priority: P1)

A composer uses `ambient_texture` in any key. Its swells use the third of the sounding chord, or the key's third when
no chord sounds, so a minor chord or a minor key gets a minor third and a major one keeps the major third.

**Why this priority**: the engine is the located cause; the rule must hold outside P001.

**Independent Test**: `test_math` slot `ambienceKeepsMode`.

**Acceptance Scenarios**:

1. **Given** a D minor context with no chords, **When** the `ambient_texture` engine runs for 64 bars, **Then** no note has
   pitch class F# and every swell that has a third uses F.
2. **Given** a C major context with no chords, **When** it runs with the same seed, **Then** the notes equal those of
   the old 0, 7, 16 rule (swell third E).
3. **Given** a D minor context with a D major chord sounding, **When** a swell falls on that chord, **Then** it uses
   F# (the plan asked for the raised third through its chord).
4. **Given** a chord without a third (power chord) in a key whose scale has no third above the root, **When** a swell
   falls on it, **Then** the swell has only the root and fifth.

### Edge Cases

- Chord with both a major and a minor third (for example a split-third symbol): the major third, as before.
- Swell root outside the key scale and no chord third: no third (never an invented raised degree).
- A1 refinement adds a raised third through its operators: measured per arm; the acceptance holds for A1 as well.
- Non-heptatonic scales (pentatonic, blues): the scale's major third above the root if present, else its minor third,
  else none.
- The swell's top note still obeys the track register; a dropped note is dropped as before.
- Unknown key scale name: the engine's existing fallback (major scale) decides the key-scale third, as for every
  other scale use in the engine.
- Swell bar with a chord change inside the four bars: the chord sounding at the swell's first beat decides, as the
  root already does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The `ambient_texture` engine MUST build each swell from the root, the fifth (7) and a third chosen as: the
  sounding chord's major third (root + 4) if its pitch classes contain it, else its minor third (root + 3); with no
  chord, or a chord without a third, the key scale's major third above the root if the scale contains it, else its
  minor third, else no third. The third is placed an octave higher (12 + interval), as before.
- **FR-002**: For a major chord or, without chords, a key whose scale has a major third above the swell root, the
  output MUST be byte-identical to the previous rule (0, 7, 16).
- **FR-003**: The engine MUST stay deterministic: the same inputs and seed give the same notes, and the random draws
  are taken in the same order as before (the third choice uses no random draw).
- **FR-004**: The plan-to-MGL conversion and the A0/A1/A2/A3 arm logic are not changed; the declared key keeps
  flowing from the plan into the MGL `KEY` and the compiled score unchanged.
- **FR-005**: The CLI test `cli.r6_lab_arm_minor_mode` MUST check, for arms A1 and A2 on P001 (prompt, genre hint and
  tempo hint from docs/lab/engineering/protocol/prompts/tuning.json) with seed 2026: F# share below 0.01 of the
  duration-weighted pitch-class histogram (`key_report.pc_histogram[6]`), `key_report.declared` and
  `key_report.stored` equal to `D minor`, `key_report.notes_only.key` tonic 2 and mode `minor` (so `mode_agrees` is
  true), and two runs byte-identical (exit 0).
- **FR-006**: The unit test slot `ambienceKeepsMode` in tests/unit/test_math.cpp MUST cover User Story 2 scenarios 1-4.
- **FR-007**: Every committed golden hash or fixture that the change alters MUST be regenerated in this feature and
  listed with old and new values in tasks.md and the implement commit; none may be edited without the listed reason.
  The engine's catalog version goes from 1 to 2. Determinism pins keep the old value beside the new one. The frozen
  benchmark records (round1-baseline.json, MG-141; round2-comparative-tuning.json, MG-286) are never edited: their
  checks accept a moved value only when docs/lab/engineering/benchmarks/engine-version-changes.json names it with its
  committed (old) and regenerated (new) value and the change id; any other movement still fails.

### Key Entities

- **Swell**: root pitch, fifth, optional third, start bar, four-bar duration, velocity from pink noise.
- **Third choice**: chord third (major first), else key-scale third (major first), else none.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: P001 seed 2026, arms A1 and A2: F# share below 1% of duration (before: 7.4% and 7.9%), and the notes-only
  estimate reads D minor (2 of 2 arms).
- **SC-002**: Major-key and major-chord swells are unchanged (scenario 2 equal note lists; existing major-key tests
  pass unchanged).
- **SC-003**: Every User Story 2 scenario passes (4 of 4).
- **SC-004 (evidence)**: `cli.r6_lab_arm_minor_mode` (log `cli.r6_lab_arm_minor_mode: OK`) and `test_math` pass in
  the targeted run, along with the touched areas (generators, MGL, lab CLI) and `^(governance|docs)\.`.

## Assumptions

- The notes-only estimate (MG-736) reads D minor once the F# is gone; if a third-poor result still reads D major,
  that is FB-029 (estimator), not this feature, and is reported, not hidden.
- No provider is called; every run is offline.
