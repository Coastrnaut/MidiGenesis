# Feature Specification: TENSION and CADENCE realisation (MG-673, R6-013)

**Feature Branch**: `feat/mg-673-tension-cadence`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-673 (R6-013) TENSION and CADENCE realisation. Why: theme T7 (Plan-field realisation and seams); informs paper reasons C17-R4, C02-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: declared fields are realised or reported as not realised (C17-R4, C02-R3). Acceptance scenarios: realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged. Failure that must be detectable: a declared field is silently ignored."

## Background

An MGL plan can declare a section `TENSION t` (0..1, 0.5 neutral) and harmony `CADENCE <type> [AT BAR n]` goals
(authentic, half, plagal, deceptive). Since MG-637 the compiler moves pitches toward tension tones or stable tones
and scales dynamics for TENSION, and shapes the cadence chord for CADENCE. The paper/code mismatch register (item 14,
C17-R4) and the Round 6 plan ask for more: the declared tension *curve* across a song must be audible in the three
surface dimensions listed by the energy model of the product (note density, register and dynamics), engines must
know where in the form they play, cadence targets must be verifiably met at the declared phrase and section ends,
and any declared field that the compiled song does not realise must be reported instead of being silently ignored.

## Clarifications

### Session 2026-12-04

- Q: What is the threshold for "the realised tension curve correlates with the declared curve"? → A: Spearman rho >= 0.7 per song on fixtures, fixed before implementation (FR-003, SC-001).
- Q: Must old songs keep their byte identity? → A: Songs without these fields keep their hashes; fixture hash changes are versioned explicitly (FR-007, FR-008, SC-004).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-009).
- Q: Which diagnostic carries a declared-but-not-realised field? → A: The existing `mgl.compile.no_effect` warning code (no new code; reversible lead decision), with a message naming the field, location and reason (FR-006).
- Q: Are THEME cells reshaped by TENSION? → A: No (MG-637 rule kept; reversible lead decision); a TENSION section without an unmuted ENGINE track is flagged as declared-not-realised (User Story 3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A declared tension curve is audible (Priority: P1)

A person or agent writes a song plan whose sections declare different TENSION values (for example a calm verse at
0.2 and a tense pre-chorus at 0.9) and compiles it with the CLI or MCP tools. The compiled song gets denser, higher
and louder where the plan declares more tension, and sparser, lower and softer where it declares less, so the
realised tension of the sections follows the declared curve.

**Why this priority**: TENSION is the plan field the paper (C17-R4) reports as stored and measured but not realised
in density, register and dynamics; it is the core of the feature.

**Independent Test**: `core.r6_tension_realised` compiles planted TENSION plans built from the frozen R6-004 fixture
songs with fixed seeds and checks the rank correlation per song between declared and realised section tension.

**Acceptance Scenarios**:

1. **Given** a frozen fixture song with at least four sections that play pitched ENGINE tracks, with a planted
   TENSION value on every section, **When** it is compiled with each fixed seed (1, 2, 3), **Then** the Spearman rank correlation
   between the declared section TENSION and the realised section tension index is at least 0.7 for that song.
2. **Given** the same planted song, **When** the three components of the realised index (density, register,
   dynamics) are correlated separately with the declared TENSION, **Then** each component's Spearman correlation is
   greater than 0 (each dimension moves with the declared curve).
3. **Given** a section with TENSION above 0.5 and the same section at TENSION below 0.5 (all else equal, same seed),
   **When** both are compiled, **Then** the higher-tension version has at least as many pitched onsets per bar, a
   mean pitch at least as high and a mean velocity strictly higher than the lower-tension version, every note stays
   inside the track's register and no two notes of a track start at the same tick with the same pitch.
4. **Given** a song without any TENSION field, **When** it is compiled before and after this feature with the same
   seed, **Then** the MIDI bytes are identical (hash preserved).
5. **Given** a section with TENSION 0.5 (neutral), **When** it is compiled, **Then** the MIDI bytes equal those of the
   same plan without the TENSION field.
6. **Given** a section with TENSION 0.9 played by a drum ENGINE track, **When** it is compiled, **Then** the drum notes
   are louder than at TENSION 0.1 and keep the same onsets and pitches (dynamics only, FR-002).
7. **Given** a section with TENSION 0.9 whose lead plays a narrative-energy (`ne_*`) engine, **When** it is compiled,
   **Then** the engine's own per-bar targets are raised by the tension offset, so its notes are denser, higher and
   louder than at TENSION 0.1 before the compiler's shaping step (FR-004).
8. **Given** a pinned fixture that declares TENSION or CADENCE and whose hash changes, **When** the feature is merged,
   **Then** its new hash is pinned and the old and new hash are listed in plan.md `Known issues` and the evidence
   README (FR-008).

---

### User Story 2 - Cadence targets are met at declared ends (Priority: P1)

A person or agent declares a CADENCE goal on a harmony (default: at its last bar, i.e. at every phrase end where the
harmony cycle ends, including the section end when the section length is a multiple of the harmony length) and
compiles the plan. At every declared cadence point that a section plays with a pitched ENGINE track, the melody
lands on the cadence target, the bass plays the cadence chord root and the chord parts put the target on top.

**Why this priority**: CADENCE is the second declared field named by C17-R4/C02-R3; the acceptance requires that the
targets are met, not only attempted.

**Independent Test**: `core.r6_cadence_realised` compiles planted CADENCE plans (four cadence types, several keys,
phrase ends inside a section and at the section end) with several seeds and checks every cadence point.

**Acceptance Scenarios**:

1. **Given** a planted plan with an AUTHENTIC, HALF, PLAGAL or DECEPTIVE goal whose chords match the goal, played by
   lead, bass and chord ENGINE tracks, **When** it is compiled with any of the fixed seeds, **Then** at every cadence
   point (each phrase end and the section end where the goal bar falls) the last lead note starting in the cadence
   chord has a target pitch class (authentic, plagal: tonic; half: the dominant's root or fifth; deceptive: the tonic
   when it is a tone of the arrival chord, else the arrival chord's root) and lasts to the chord end, the first bass
   note in the cadence chord is its root, and the highest chord-part note at the chord onset has a target pitch class;
   drum and percussion tracks are not shaped and not checked.
2. **Given** a planted plan whose lead track uses a phrase-architecture or narrative-energy engine, **When** it is
   compiled, **Then** that engine receives its position in the form (section index and count, the declared section
   tension and the cadence points inside its span), and the realised song still meets scenario 1.
3. **Given** a plan without CADENCE goals and without TENSION, **When** it is compiled before and after this feature,
   **Then** the MIDI bytes are identical.

---

### User Story 3 - Unrealised declared fields are flagged (Priority: P2)

When a declared TENSION or CADENCE cannot act on the compiled notes, the compile result carries a warning that names
the field, the section or cadence point and the reason, so a person, an agent or an experiment runner can tell a
realised field from a declared-but-not-realised one.

**Why this priority**: the failure the feature must make detectable is a silently ignored declared field.

**Independent Test**: part of both named tests: planted plans where the field cannot act must produce the warning;
plans where it acts must not.

**Acceptance Scenarios**:

1. **Given** a section with TENSION other than 0.5 in which no unmuted ENGINE track plays (themes only, or every
   track muted), **When** it is compiled, **Then** the compile result has a `mgl.compile.no_effect` warning at that
   section's `tension` path stating that the TENSION is declared but not realised and why.
2. **Given** a section with TENSION other than 0.5 in which only drum or percussion ENGINE tracks play, **When** it
   is compiled, **Then** the result has a `mgl.compile.no_effect` warning at the section's `tension` path stating
   that only dynamics are realised (density and register are not).
3. **Given** a cadence point that a section plays with pitched ENGINE tracks where no such track has a note in the
   cadence chord (for example `DENSITY 0`), or where a track with a note there misses its target, **When** it is
   compiled, **Then** the result has one `mgl.compile.no_effect` warning at the harmony's `cadences` path naming the
   cadence type, the score bar and the tracks concerned and stating that it is declared but not realised.
4. **Given** any planted plan of User Stories 1 and 2 where the field acts, **When** it is compiled, **Then** no
   declared-not-realised warning names that field.

### Edge Cases

- TENSION 0.5 is neutral: nothing changes and nothing is flagged.
- TENSION outside 0..1 stays a validation error (unchanged); a non-finite value is never realised.
- A section shorter than the cadence bar: unchanged MG-637 harmony-level warning; the new per-point check only covers
  cadence points that a section actually plays.
- Density realisation never removes the first note of a bar or a note on a strong beat, so a low-tension section is
  never emptied; register realisation never leaves the track register.
- A cadence point whose previous chord lies in another section: the approach note is not changed (MG-637 rule kept).
- Locked sections reproduced from a base score are not recompiled and are not checked.
- Drums and percussion: dynamics only; they are excluded from the realised index.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compiler MUST realise a section TENSION other than 0.5 on every unmuted pitched ENGINE cell of the
  section in three dimensions at once: density (more onsets above 0.5, fewer below), register (higher mean pitch
  above 0.5, lower below, within the track register) and dynamics (louder above 0.5, softer below), in addition to
  the MG-637 tension-tone shaping, deterministically per seed.
- **FR-002**: Drum and percussion ENGINE cells MUST keep the MG-637 behaviour (dynamics only).
- **FR-003**: The realised section tension index MUST be defined as: for each pitched track with ENGINE material and
  each section in which it sounds, D = distinct onsets per bar, R = mean MIDI pitch, V = mean velocity; each value is
  taken relative to the same track over all its sections (D and V divided by the track's mean, R minus the track's
  mean), so tracks that play only some sections do not bias the curve; a section's component is the mean over the
  tracks sounding in it; within one song each component is ranked over the sections with such tracks (average ranks
  for ties) and the index is the mean of the three ranks. On
  every planted fixture song (FR-010) Spearman(declared TENSION, index) MUST be >= 0.7, and each component's Spearman
  correlation with the declared TENSION MUST be > 0.
- **FR-004**: Every ENGINE run MUST receive a position-in-form cue: the section index and section count, the declared
  section tension (if any) and the declared cadence points inside the section; the narrative-energy engines MUST
  shift their per-bar targets by the declared tension offset, and the phrase-architecture engines MUST place their
  cadence arrival at the declared cadence points inside their span. Engines that do not read the cue MUST produce
  unchanged output.
- **FR-005**: At every declared cadence point that a section plays with pitched ENGINE tracks, the realised notes MUST
  meet the cadence targets of User Story 2 scenario 1 for every role that has a note there.
- **FR-006**: The compiler MUST flag, as a `mgl.compile.no_effect` warning naming the field, location and reason, every
  declared TENSION (other than 0.5) that no unmuted ENGINE track can realise, every TENSION realised as dynamics only,
  and every cadence point played with pitched ENGINE tracks where no such track has a note in the cadence chord or a
  track with a note there misses its target (the warning names the tracks). No new diagnostic code
  and no new exit code are introduced; the warning does not change the exit code of `mgl compile`.
- **FR-007**: Plans without TENSION and without CADENCE MUST compile to byte-identical MIDI as before this feature; a
  plan with TENSION 0.5 MUST compile like the same plan without TENSION.
- **FR-008**: Fixtures whose pinned hashes change because they declare TENSION or CADENCE MUST be re-pinned explicitly,
  each change listed with its old and new hash in the plan's Known issues / versioning note and in the evidence.
- **FR-009**: The realisation MUST run in the Qt-free core, offline, without network access or provider calls.
- **FR-011**: Evidence logs MUST contain no credentials and no home-directory path (written as `%USERPROFILE%`).
- **FR-010**: The planted fixture set MUST be derived from the frozen R6-004 songs (`tests/fixtures/r6/main/songs`) by
  adding a planted TENSION value to every section; the songs used, the planted values and the seeds MUST be fixed
  in the test before implementation and recorded in the plan.

### Key Entities

- **Declared field**: a section TENSION value or a harmony CADENCE goal in the plan.
- **Cadence point**: one score position where a declared cadence goal applies (the last chord of the goal bar of each
  played statement of the harmony), with its type, chord root, target pitch classes and score bar.
- **Phrase end / section end**: a phrase end is the last bar of each statement of a harmony cycle inside a section; the
  section end is the section's last bar. A declared CADENCE (default goal bar: the harmony's last bar) falls on every
  phrase end, and on the section end when the section length is a multiple of the harmony length.
- **Position-in-form cue**: what an engine is told about where it plays: section index, section count, declared
  tension, cadence points inside its span.
- **Realised section tension index**: the per-section mean of the density, register and dynamics ranks (FR-003).
- **Declared-not-realised warning**: a `mgl.compile.no_effect` warning naming a declared field that does not act.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted fixture song, Spearman(declared TENSION, realised index) >= 0.7 and each component's
  correlation > 0, for each of the fixed seeds 1, 2 and 3 (`core.r6_tension_realised`).
- **SC-002**: 100% of the planted cadence points meet their targets for every role with a note there, over the fixed
  seeds 1..5 (`core.r6_cadence_realised`).
- **SC-003**: 100% of the planted unrealisable fields produce a declared-not-realised warning, and 0 realised fields do.
- **SC-004**: 100% of the checked plans without TENSION and CADENCE keep their MIDI hash; every changed pinned hash is
  listed explicitly.
- **SC-005**: Both named tests pass in the Release build (feature slot) and in the Qt-free core build (lead's batch
  gate; slots never build the core presets); evidence (command, exit code,
  log sha256, revision) is stored under `.autonomy/evidence/MG-673/`.

## Assumptions

- The song engine path (`composeSong`, MG-637 follow-up) keeps its current tension realisation; this feature changes
  the MGL compiler path only, so song-engine hashes are unchanged.
- THEME cells (written notes) are not reshaped by TENSION (MG-637 rule kept); a section whose pitched material is only
  themes is flagged, not altered.
- The existing `mgl.compile.no_effect` code carries the declared-not-realised warnings (product-facing diagnostic
  code kept; no new code).
- Offline only, zero outbound connections, 0 USD; no listening and no participant step.
