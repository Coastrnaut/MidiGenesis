# Feature Specification: Section ENERGY ramps note velocities as the MGL grammar says

**Feature Branch**: `feat/mg-894-895-energy-composite` (spec directory `specs/894-mg-894-section-energy-ramps-note-velocities-as-the`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-894 (engineering amendment followups1206b, no research id). Section `ENERGY a TO b` ramps note velocities as the MGL grammar says (MG-653 defect). PM finding 2026-12-06: docs/mgl/grammar.md says '`ENERGY a TO b` ramps note velocities across the section', but `studio export` output is byte-identical for section ENERGY 0.0 through 0.5 and note velocity falls at 0.9. Velocity must be a non-decreasing function of section energy over 0.0..1.0 with no dead zone; `ENERGY a TO b` interpolates from a to b; a single `ENERGY a` is the constant ramp a; the interaction with TENSION dynamics and the 1..127 range is stated in the grammar. Hand-built fixtures only (never the 24 R6-004 songs, E03 output or out/r6-holdout). Changed fixture hashes are listed with a version note; plans without ENERGY or with a constant ENERGY 0.5 stay byte-identical. Lands before MG-769. Qt-free core."

## Context

The MGL grammar (docs/mgl/grammar.md, SECTION) says: "`ENERGY a TO b` ramps note velocities across the section." A person or agent who writes a section ENERGY therefore expects louder notes for higher energy and softer notes for lower energy.

What the compiled plan does today (reproduced 2026-12-06 on a hand-built one-section plan with a lead, a bass and a rock drum track):

1. A constant section `ENERGY a` reaches only engines that declare an `energy` parameter. Drum engines receive it with the threshold-only response kept by MG-653 for pinned plans, so their output is byte-identical for every value from 0.0 to 0.5 and changes only at pattern thresholds. Lead and bass engines without an `energy` parameter are identical at every energy.
2. The velocity ramp (MG-637) runs only when the section declares `ENERGY a TO b` with a different from b, and it keeps the start velocity unchanged, so the absolute energy a has no effect on loudness.
3. Where a drum pattern threshold adds soft hits (for example from 0.8 to 0.9), the mean velocity of the section falls although energy rises.

So energy has a dead zone and is not monotone, which contradicts the grammar text. MG-653 has passed, so the fix is this new id (cycle-time rule 8). The fix changes the frozen build, so it lands before the MG-769 evidence freeze.

## Clarifications

### Session 2026-12-06

- Q: What loudness does a given energy mean? → A: (lead decision, reversible, derived from the grammar text "ramps note velocities") Each note's velocity is multiplied by the energy factor g(e) / g(0.5) with g(e) = 0.6 + 0.4 e, the curve the MG-637 ramp already uses. Energy 0.5 is neutral (factor 1), like TENSION 0.5 and like the energy a section without ENERGY is given by the arrangement; energy 0 gives factor 0.75 and energy 1 gives factor 1.25.
- Q: Which energy applies to a note inside a ramp? → A: e(t) = a + (b - a) t, where t is the note's onset position in the section from 0 (section start) to 1 (section end). A single `ENERGY a` is the constant ramp a.
- Q: Which notes does it act on? → A: Every note of the section on every track, as the MG-637 ramp already does (engine notes, THEME and PHRASE notes alike; drums and pitched tracks alike).
- Q: Order with TENSION dynamics and the velocity range? → A: TENSION dynamics (1 + 0.3 d) act first; the energy factor multiplies the result; the result is rounded to the nearest whole number and kept within 1..127.
- Q: What happens to the drum pattern response? → A: A drum engine still receives a section ENERGY as its pattern energy with the threshold-only response (MG-653 `energy_velocity = 0`), so the drum pattern is unchanged; its notes now also get the energy factor. `PARAM energy` and `PARAM energy_velocity` on a track keep their MG-653 meaning.
- Q: Which songs keep their bytes? → A: Plans with no section ENERGY, and plans whose every section ENERGY starts at 0.5 (a constant 0.5, or a ramp 0.5 TO b, which already started at the neutral velocity), compile to byte-identical output. Every other plan with a section ENERGY changes velocity only (onsets, pitches and durations unchanged).
- Q: Hash changes? → A: Every committed fixture, golden or pin whose value changes is listed in this feature (old value, new value, file) with the version note "MG-894: section ENERGY velocity factor"; a determinism pin is never changed in place (a new version entry is added beside the old one, as the pin manifest requires).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; no credentials, consent or resend behaviour is touched.
- Q: Which fixtures may the tests use? → A: Only hand-built MGL plans written for this feature and existing development fixtures; never the 24 R6-004 songs (tests/fixtures/r6), E03 output or out/r6-holdout, which are neither read, rendered nor measured by this feature's spec or tests (research no-peek rule).
- Q: What exactly is "the mean note velocity of a section"? → A: The arithmetic mean of the velocities of all notes whose onset lies in the section (all tracks for the section mean, one track for a per-track mean); in an exported MIDI file, the mean of the note-on velocities (velocity above 0) in the section's tick range.
- Q: Which route does the export test use, and with which seed? → A: `studio export --input PLAN --format mid --out DIR --json` on the studio CLI host `midigenesis_ws` (the documented headless route; it compiles the plan with the default seed), and the core test compiles with the same default seed, so both see the same notes.
- Q: Which hand-built fixture does the grid use? → A: One 4-bar section in C major at 100 BPM, 4/4, harmony C | Am | F | G, three tracks: a lead (`contour_arch`), a bass (`bass_octave`) and drums (`drums_rock` with `PARAM velocity = 0.8`, the MG-653 loudness option), whose velocities never reach 1 or 127 at any grid level (the test checks that no note of the fixture sits at 1 or 127, so the clamp cannot hide a step); the ramp checks use a track of identical repeated notes (a PHRASE tiled across the section) so only the factor moves the velocity.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Higher section energy plays louder (Priority: P1)

A person or agent writes a section with `ENERGY a` and exports the song. Raising the energy makes the section louder at every step of 0.1 and lowering it makes it softer; no band of values plays identically.

**Why this priority**: This is the defect: the grammar promises velocity follows ENERGY, and experiments (E03) treat a dead zone as a falsifier.

**Independent Test**: Compile a hand-built one-section plan (lead, bass and drums, velocities away from 1 and 127) at ENERGY 0.0, 0.1, ..., 1.0 and compare the mean note velocity of the section (test `core.r6_energy_velocity_monotone`); export the same plans with `studio export --format mid` and compare the exported velocities (test `cli.r6_energy_velocity_export`).

**Acceptance Scenarios**:

1. **Given** the hand-built plan at ENERGY e and at ENERGY e + 0.1 for every step of the grid 0.0..1.0, **When** both are compiled with the same seed, **Then** the mean note velocity of the section is strictly higher at e + 0.1 (10 adjacent pairs, every one strictly increasing, so no dead zone), for the whole section and for each track on its own.
2. **Given** the same plans, **When** each is exported with `studio export --format mid`, **Then** the mean note-on velocity of the exported MIDI file is strictly increasing over the grid in the same way, and equals the compiled song's mean (the export writes the compiled velocities unchanged).
3. **Given** a pitched track whose notes are identical at every energy, **When** energy rises, **Then** every single note's velocity is non-decreasing (no note becomes softer).

---

### User Story 2 - ENERGY a TO b ramps across the section (Priority: P1)

A person writes `ENERGY a TO b` to build up or wind down a section and hears the velocities move from a's loudness at the start to b's loudness at the end.

**Why this priority**: The ramp is the grammar's own example; it must agree with the constant case (a single ENERGY a is the ramp a TO a).

**Independent Test**: Compile hand-built plans with `ENERGY 0.1 TO 0.9` and `ENERGY 0.9 TO 0.1` and compare the mean velocity of the first and the last bar (test `core.r6_energy_velocity_monotone`).

**Acceptance Scenarios**:

1. **Given** a section `ENERGY 0.1 TO 0.9` on a track of identical repeated notes, **When** compiled, **Then** the velocity is non-decreasing from note to note and the last bar's mean velocity is strictly higher than the first bar's.
2. **Given** a section `ENERGY 0.9 TO 0.1` on the same track, **When** compiled, **Then** the velocity is non-increasing and the last bar's mean velocity is strictly lower than the first bar's.
3. **Given** a section `ENERGY a TO b` and the same plan with a constant `ENERGY a`, **When** compiled, **Then** the first note at the section start has the same velocity in both (the ramp starts at a's loudness).

---

### User Story 3 - Songs without energy, or at the neutral energy, keep their bytes (Priority: P1)

A person who wrote no section ENERGY, or ENERGY 0.5, gets exactly the same song as before this change, and every other changed fixture is named.

**Why this priority**: The constitution requires historical fixture hashes to stay or to change explicitly with a version note.

**Independent Test**: Compile hand-built plans without ENERGY and with ENERGY 0.5 (and `ENERGY 0.5 TO 0.8`) and compare their output with hashes pinned before this change (test `core.r6_energy_velocity_monotone`); the full Release suite passes with every changed pin listed in this feature.

**Acceptance Scenarios**:

1. **Given** a hand-built plan without section ENERGY, **When** compiled, **Then** its composition hash equals the hash pinned before this feature.
2. **Given** the same plan with `ENERGY 0.5`, **When** compiled, **Then** its pitched tracks equal the plan without ENERGY note for note (0.5 is neutral; the drum track differs only because a drum engine plays its default pattern energy when no section ENERGY is given, MG-653 behaviour this feature does not change, and the composition records the declared section energy) and its composition hash equals the hash pinned before this feature.
3. **Given** the same plan with `ENERGY 0.5 TO 0.8`, **When** compiled, **Then** its hash equals the hash pinned before this feature (a ramp that starts at 0.5 is unchanged).
4. **Given** any committed fixture, golden or pin whose value changes, **When** this feature is reviewed, **Then** the change is listed in the feature's hash change table with the old and new value and the version note, and a determinism pin keeps its old value beside a new version entry.

---

### User Story 4 - The grammar text and the behaviour agree (Priority: P2)

A person reading docs/mgl/grammar.md learns exactly how ENERGY changes velocity, how it combines with TENSION and what range the result has.

**Why this priority**: The defect was a gap between the grammar text and the behaviour; the text must state the rule the tests check.

**Independent Test**: The grammar's SECTION paragraph states the factor, the neutral value, the ramp interpolation, the order with TENSION and the 1..127 range, and the MGL coverage descriptions of `section.energy` and `section.energy_to` say the same (test `core.r6_energy_velocity_monotone` checks the factor values stated in the grammar: 0.75 at 0, 1 at 0.5, 1.25 at 1).

**Acceptance Scenarios**:

1. **Given** docs/mgl/grammar.md, **When** a reader looks up ENERGY, **Then** the text states: velocities are scaled by (0.6 + 0.4 e) / 0.8, energy 0.5 is neutral, `ENERGY a TO b` interpolates linearly by note onset, a single ENERGY a is the constant ramp, TENSION dynamics apply first, and the result is rounded and kept within 1..127.
2. **Given** the coverage entry `section.energy`, **When** read, **Then** it no longer says energy only reaches engines with an energy parameter; it names the velocity factor too.

### Edge Cases

- Velocities already at 127 (or at 1) cannot rise (or fall) further; the clamp keeps them in range, so the strict increase is required only on fixtures whose velocities stay inside 1..127 over the grid (the hand-built fixtures are chosen that way).
- A section of zero length or with no notes: nothing changes and nothing fails.
- A note that starts exactly at the section end (t = 1) gets e = b; a note before the section start is not part of the section cell.
- A drum pattern threshold that adds soft hits between two grid levels: the factor rises by about 5 % per 0.1 step; the hand-built drum fixture must still show a strictly increasing mean (checked by the test); if a catalogue drum pattern ever made the mean fall, the test names the engine and the step.
- A track `PARAM energy` overrides the engine's pattern energy only; the section velocity factor still follows the section ENERGY.
- A track `PARAM energy_velocity = 1` (MG-653 opt-in) keeps the engine's own continuous response; the section factor applies on top.
- The legacy full-song engine (`midigenesis generate`) is not changed: it already scales velocities by section energy (0.75 + 0.35 e) and its outputs keep their hashes.
- An existing committed test whose input is one of the R6-004 songs and whose pinned value changes because of the factor: only the pinned value is updated from the test's own output (the song is not read, rendered or measured by this feature), the change is listed in the hash change table and reported to the lead.
- Lint `mgl.compile.no_effect` for `ENERGY a TO a` stays (a ramp from a value to the same value is written more simply as ENERGY a).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compiling an MGL plan MUST multiply the velocity of every note in a section that declares `ENERGY a` (optionally `TO b`) by g(e(t)) / g(0.5), where g(e) = 0.6 + 0.4 e (e clamped to 0..1), e(t) = a + (b - a) t, b = a when no `TO` is given, and t = (note onset - section start) / (section length), clamped to 0..1 (t = 0 for a note at the section start).
- **FR-002**: The factor MUST act after TENSION dynamics; the result MUST be rounded to the nearest whole number and kept within 1..127.
- **FR-003**: A plan with no section ENERGY, and a section whose ENERGY starts at 0.5, MUST compile to byte-identical output to the build before this feature.
- **FR-004**: On the hand-built fixtures, the mean note velocity of the section MUST be strictly increasing over the ENERGY grid 0.0, 0.1, ..., 1.0 (every adjacent pair) for the whole section and per track, through the core realisation and through `studio export --format mid`.
- **FR-005**: Within a section `ENERGY a TO b`, velocities on a track of identical repeated notes MUST be non-decreasing when a < b and non-increasing when a > b, with the last bar's mean strictly above (a < b) or below (a > b) the first bar's.
- **FR-006**: A drum engine MUST keep receiving a section ENERGY as its pattern energy with the threshold-only response (MG-653); its notes MUST also get the velocity factor of FR-001. Track parameters `energy` and `energy_velocity` keep their MG-653 meaning.
- **FR-007**: Only velocities may change: onsets, durations, pitches, channels, track order and note counts of every compiled plan MUST be unchanged by this feature.
- **FR-008**: docs/mgl/grammar.md and the MGL coverage descriptions of `section.energy` and `section.energy_to` MUST state the rule of FR-001 and FR-002 (factor, neutral value, interpolation, order with TENSION, range).
- **FR-009**: Every committed fixture, golden or pin whose value changes MUST be listed in the feature's hash change table with old value, new value, file and the version note "MG-894: section ENERGY velocity factor"; determinism pins MUST gain a new version entry instead of changing in place.
- **FR-010**: The MG-653 test `core.r6_energy_response` scenario that expects identical drum tracks at section ENERGY 0.1 and 0.4 without opt-in MUST be updated to expect identical drum patterns (onsets and keys) with different velocities, recorded as an MG-894 change.
- **FR-011**: The spec, fixtures and tests of this feature MUST NOT read, render or measure the 24 R6-004 songs, E03 output or out/r6-holdout.
- **FR-012**: The change MUST stay in the Qt-free, network-free core; no provider, consent, credential or resend behaviour changes.

### Key Entities

- **Section energy**: the start value a and optional end value b of a section's ENERGY item, each 0..1.
- **Energy factor**: g(e) / g(0.5) for the energy at a note's onset; 0.75 at 0, 1 at 0.5, 1.25 at 1.
- **Hash change table**: the list of committed fixture, golden and pin values this feature changes (file, old, new, version note).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10 of 10 adjacent pairs of the ENERGY grid give a strictly higher section mean velocity on the hand-built fixture, both for the compiled song and for the exported MIDI file (`core.r6_energy_velocity_monotone`, `cli.r6_energy_velocity_export`).
- **SC-002**: 0 notes become softer when energy rises on a pitched track whose notes are otherwise identical.
- **SC-003**: Rising and falling ramps move the last bar's mean velocity above and below the first bar's in 2 of 2 cases.
- **SC-004**: 3 of 3 neutral plans (no ENERGY, ENERGY 0.5, ENERGY 0.5 TO 0.8) keep their pinned hashes.
- **SC-005**: Every changed committed hash is listed in the hash change table (0 unlisted changes; the full Release suite passes).
- **SC-006**: `ctest --preset windows-msvc-release -R "^(core\.r6_energy_velocity_monotone|cli\.r6_energy_velocity_export)$"` passes.

## Assumptions

- The curve g(e) = 0.6 + 0.4 e is reused from the MG-637 ramp so the constant and ramped cases agree; changing the curve later is a new id with new versioned hashes.
- `studio export --format mid` writes the compiled notes of the workspace revision, so the export test checks the same velocities as the core test after MIDI writing.
- The legacy full-song engine keeps its own section-energy scaling (0.75 + 0.35 e) and is out of scope.
- The hand-built fixtures use engines whose velocities stay well inside 1..127 over the grid (base velocities about 60..100), so clamping does not hide a step.
- Dependencies: MG-653 (drum energy response), MG-637 (ramp), MG-651/MG-652 (pin manifest and goldens). MG-769 waits on this feature.
