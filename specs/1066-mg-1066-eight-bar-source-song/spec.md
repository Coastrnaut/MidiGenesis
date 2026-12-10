# Feature Specification: Eight-bar source to song

**Feature Branch**: `round8/mg-1063-1067-rhythm` (group G15; spec folder `specs/1066-mg-1066-eight-bar-source-song`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1066 (Round 8, handle F17-a, group G15, wave 3). Plan entry "MG-1066 — F17-a Eight-bar source to song"
in `docs/lab/engineering/rounds/round8/round8-plan.md` (scope: 8-bar source to song, one composer with the role
runner and harmony step taken from the song engine keeping F18's branch, role dropout, transitions, baseline arm;
files `include/.../arrange/song_from_source.h`, `src/arrange/song_from_source.cpp`, check test); master plan §R8F17
and §6 R8F17-AC01, AC03, AC04, AC06. Predecessors MG-1044 (comparison kit), MG-1054 (finding record), MG-1063 (F18
coordinated branch). Start: PRE: listening is an owner item and is not evaluated here.

Audit (this branch): the song engine composes a whole song from a preset (harmony from a grammar, every role
generated); nothing takes an existing 8-bar idea and keeps it. Arrangement templates filter roles per section, and
`generateTransition` makes fills and pickups for a window before a boundary. This feature adds a song-from-source
composer that reuses those steps; the song engine's own output stays byte-identical.

## Clarifications

### Session 2026-12-10

Autonomous run: recommended reversible defaults; recorded as lead-reviewable decisions in the commit.

- Q: How does a section's role list apply to source tracks? → A: By the track's role: a source track sounds in a
  section only when the section carries the source and lists the track's role; generated tracks need only the role.
- Q: What are the output track order and channels? → A: Source tracks first (their channels kept), then generated
  roles in preset order, then the Transitions track if any pickup was placed; new tracks get channels from the
  existing channel assignment (drums on the drum channel); every id is reallocated.
- Q: When is a song "repeat-only"? → A: When, ignoring note ids and lock flags, every track's notes equal those of the
  repeat_only arm for the same source and bars and the song has no generated track with notes.
- Q: What does the existing arm receive? → A: The song engine with the preset, the request's sections (label, type,
  bars, energy) and seed; the role lists, source and transitions are not inputs it has, so they are ignored there.
- Q: Does the proposed arm use the coordinated kick-bass route? → A: Not in this slice (off); the shared runner keeps
  that branch for the song engine, and a later recipe may opt in.

## User Scenarios & Testing *(mandatory)*

The users are a person who has an 8-bar idea (a locked hook over a chord loop) and wants a full arrangement around
it, and the producer reviewer who checks the actual sections, roles and protected material.

### User Story 1 - 64-bar arrangement from an 8-bar locked hook (Priority: P1)

**Why this priority**: R8F17-AC01; the first usable loop-to-song path.

**Independent Test**: a hand 8-bar source (locked Lead hook, Chords track, a chord list), 64 requested bars as intro 8
/ build 8 / chorus 16 / break 8 / final 24 (sum 64) on the synthwave preset, seed 1; compare the output timeline with
an independent per-bar tick table.

**Acceptance Scenarios**:

1. **Given** the source and the five sections, **When** the song is composed, **Then** it is exactly 64 bars (last
   section ends at bar 64, no note ends after it), its sections carry the requested labels, bars and energies in
   order, and its chord list repeats the source chords every 8 bars (R8F17-AC01).
2. **Given** the locked Lead hook, **When** composed, **Then** in every section that carries the source the hook notes
   are an exact copy (start offset by the section's 8-bar cycle, pitch, velocity, duration, cut only at the section
   end) and every copied note stays locked.
3. **Given** the composed song, **When** it is diagnosed against the request, **Then** there is no finding; **Given**
   the same song cut to 56 bars, **Then** `arrangement.truncated`; **Given** the plain repetition of the source to 64
   bars, **Then** `arrangement.repeat_only` (R8F17-AC01 negative).
4. **Given** a source that is not exactly 8 bars, has no chords, or sections whose bars do not add up to the requested
   total, **When** composed, **Then** it is refused (`song_from_source.bad_source`, `song_from_source.no_harmony`,
   `song_from_source.bar_mismatch`) with no output.

---

### User Story 2 - Role dropout and re-entry (Priority: P1)

**Why this priority**: R8F17-AC03.

**Independent Test**: the break section's role list omits Drums; per-section role list of the actual notes.

**Acceptance Scenarios**:

1. **Given** the break lists no Drums, **When** composed, **Then** the Drums track has no note starting in the break
   and has notes in the build, chorus and final sections (re-entry at the first bar of the final section).
2. **Given** a song where Drums notes were removed from the chorus (which lists Drums), **When** diagnosed, **Then**
   `arrangement.role_missing` names the chorus and Drums; **Given** a song with a Drums note planted in the break,
   **Then** `arrangement.role_unexpected` (R8F17-AC03 negative).

---

### User Story 3 - Local transitions (Priority: P2)

**Why this priority**: R8F17-AC04.

**Independent Test**: the chorus asks for a fill in, the final asks for a pickup; event diff against the same request
without transitions.

**Acceptance Scenarios**:

1. **Given** transitions requested, **When** composed, **Then** every changed event lies inside the window of the last
   4 beats before its boundary, the fill notes are in the Drums track (replacing its notes in that window only), the
   pickup notes are in a Transitions track, protected notes are unchanged and the harmony is unchanged.
2. **Given** a Transitions-track note planted outside any window, **When** diagnosed, **Then**
   `arrangement.transition_scope` (R8F17-AC04 negative). **Given** a protected note changed, **Then**
   `arrangement.protected_changed`.
3. **Given** a fill into a section whose previous section lists no Drums, **When** composed, **Then** the fill is
   skipped and the report says so (no drums are invented in a section that excludes them).

---

### User Story 4 - Baseline comparison on the same brief (Priority: P2)

**Why this priority**: R8F17-AC06.

**Independent Test**: the three arms on the US1 brief.

**Acceptance Scenarios**:

1. **Given** the US1 brief, **When** the comparison runs, **Then** it returns three arms in fixed order (repeat_only,
   existing, proposed), each with its SMF hash, total bars, per-section role list and diagnosis finding count, an
   uncertainty note that no listening was done, and no winner, ranking or score field.
2. **Given** the same brief twice, **When** compared, **Then** the arms are byte-identical; each arm is generated from
   the request's seed only (no seed search, no best-seed selection) (R8F17-AC06 negative).

### Edge Cases

- A section shorter than 8 bars carries the first bars of the source cycle; a section of 12 bars carries 1.5 cycles.
- A source track that is not locked is still source material: copied like the hook, but not protected.
- A preset role already present among the source tracks is not generated again (the source track plays it).
- A role engine failure falls back as in the song engine (reported); a section with no runnable engine stays silent
  for that role and the diagnosis reports `arrangement.role_missing`.
- Sections: 1..32 sections, 1..512 bars each, total 1..512 bars (`song_from_source.bad_sections` otherwise).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compose a song from: an 8-bar source composition (its tracks, its chord list, its tempo
  and meter), an ordered list of sections (label, type, bars, energy, role list, carries-source flag, transition-in:
  none, fill or pickup), the requested total bars, a preset id and a seed.
- **FR-002**: Refusals with no output: source not exactly 8 bars (its length as its sections declare, or without
  sections the bar holding its last note end) or a note ending after bar 8 (`song_from_source.bad_source`); no chord in the
  source (`song_from_source.no_harmony`); section bars not summing to the requested total
  (`song_from_source.bar_mismatch`); section count or bars out of bounds, or an unknown transition kind
  or a transition into the first section (`song_from_source.bad_sections`); unknown preset (the preset lookup's code).
- **FR-003**: The output MUST be exactly the requested bars long with the requested sections in order; its chord list
  is the source chord list repeated every 8 bars and cut at section ends; its tempo and meter are the source's.
- **FR-004**: Source tracks MUST be copied into every section that carries the source and lists the track's role, as
  the source's 8-bar cycle (bar offset within the section modulo 8), each note cut at the section end; locked source
  tracks are protected: notes identical apart from the start offset and that cut, and still locked.
- **FR-005**: Preset roles not present among the source tracks MUST be generated per section with the song engine's
  role runner (same register lane, parameters, fallback, energy velocity scaling and `<track>#<section index>` random
  substream), reading the tiled source harmony, and only in sections whose role list includes the role.
- **FR-006**: A fill MUST replace the Drums notes in the last 4 beats before its section's boundary with the existing
  transition generator's fill (only when the previous section lists Drums, else skipped and reported); a pickup MUST
  add the generator's pickup notes to a Transitions track in the same window. Nothing else changes.
- **FR-007**: The diagnosis MUST compare a song with its request and return MG-1054 findings:
  `arrangement.truncated` (fewer bars than requested), `arrangement.repeat_only` (every track's notes equal the plain
  repetition of the source), `arrangement.role_missing` (a listed role with a track has no note in a section),
  `arrangement.role_unexpected` (a track other than Transitions has a note starting in a section that does not list
  its role, outside a transition window), `arrangement.protected_changed` (a protected note differs from the source copy),
  `arrangement.transition_scope` (a Transitions note outside every requested window).
- **FR-008**: The comparison MUST run three arms on one brief: repeat_only (the source repeated to the total bars),
  existing (the song engine with the preset, the same sections and seed) and proposed (FR-001), returning per arm the
  SMF hash, bars, per-section role list and finding count, plus an uncertainty note; it MUST NOT pick a winner, rank
  or score the arms, or try other seeds.
- **FR-009**: The song engine's default output and the F18 coordinated route MUST stay byte-identical (the MG-1063
  parity pins and coordinated cases keep passing) after its role runner steps are shared.
- **FR-010**: The composer MUST be deterministic for the same inputs and seed and MUST NOT read the network, a
  provider or any file.

### Key Entities

- **Source**: 8 bars of tracks, chords, tempo and meter; locked tracks are protected material.
- **Source section**: label, type, bars, energy, roles, carries-source, transition-in.
- **Arm summary**: arm name, SMF hash, bars, roles per section, finding count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The 64-bar song matches the independent tick table: 64 bars, 5 sections, 100% of protected notes exact,
  chords repeating every 8 bars (evidence: `core.song_from_source` ctest log).
- **SC-002**: Drums are silent in the break and present in the 3 drum sections; the 2 planted role faults are each
  reported with the expected code.
- **SC-003**: 100% of transition changes lie inside their windows; the planted out-of-scope note and the changed
  protected note are each reported.
- **SC-004**: The comparison returns exactly 3 arms with no winner field, byte-identical on a repeat run.
- **SC-005**: The 10 song-engine parity pins and the coordinated cases of `core.rhythm_guide` still pass.

## Assumptions

- Groove, humanization and orchestration thinning are not applied on this path (they would move protected notes);
  generated parts keep the engine's grid timing. A later recipe may add them for generated tracks only.
- The harmony step of the song engine (grammar progressions) is not used: the source carries the harmony. The role
  runner (lane, parameters, fallback, velocity scaling) is the shared part.
- Odd meters, pickups across the source and long form/cancel belong to MG-1067.
- Listening is not evaluated (PRE); no provider, network or holdout input; Qt-free core.
