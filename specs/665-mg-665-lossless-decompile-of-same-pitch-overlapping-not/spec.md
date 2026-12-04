# Feature Specification: Lossless decompile of same-pitch overlapping notes

**Feature Branch**: `feat/mg-665-lossless-decompile`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-665 (R6-224), preamble S1. Lossless decompile of same-pitch overlapping notes. Why: theme T8 (Export fidelity); informs paper reasons C08-R1, C01-R2 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: the decompiler loses no note event. Acceptance: the two X8 plans with overlaps roundtrip with identical note events; a planted same-pitch overlap fixture roundtrips identically; all existing decompile tests pass unchanged or with an explicit version note. Failure that must be detectable: any note event lost or added on the overlap fixtures."

## Clarifications

### Session 2026-12-04

- Q: Why a sibling track? → A: The decompiler drops the later note today because a same-pitch overlap on one track is ambiguous as MIDI note on and off pairs (`mgl.decompile.overlap`); a sibling lane keeps the instrument and role without a new language construct.
- Q: Old output changes? → A: Only for inputs that had overlaps, which were lossy before; recorded fixture hashes of other inputs stay unchanged.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Decompiling a score with same-pitch overlaps keeps every note (Priority: P1)

A person or agent decompiles a score (a project or a MIDI file) into an editable MGL plan with `midigenesis mgl decompile`.
Some tracks contain two notes of the same pitch that overlap in time (a later note starts before an earlier note of the
same pitch has ended). Today the later note is dropped with the warning `mgl.decompile.overlap`. After this feature every
such note is kept: it is placed in an overflow lane, a sibling track of the same instrument and role named after the
original track with the suffix `_overlap`, and compiling the plan again gives exactly the same note events as the
original score.

**Why this priority**: Decompile is the route by which recorded songs, imported MIDI and LLM-written plans become
editable plans again; any silent or reported loss of notes breaks roundtrip fidelity (theme T8) and the X8 measurement.

**Independent Test**: The ctest `mgl.r6_decompile_overlap_lossless` decompiles a planted overlap fixture and the two X8
plans' compiled scores, compiles the plans, and compares the multiset of note events per original track (its own notes
plus the notes of its overflow lanes) with the original.

**Acceptance Scenarios**:

1. **Given** a planted score fixture whose tracks contain same-pitch overlaps (partial overlap, identical start, a note
   fully inside a longer one, and a triple overlap that needs two overflow lanes), **When** it is decompiled and the plan
   is compiled, **Then** for every original track the note events (start, duration, pitch, velocity, articulation) of the
   track and its overflow lanes equal the original note events exactly: no event is lost and none is added.
2. **Given** the two recorded X8 plans with overlaps (Qwen `local-llm-tools` P012 seed 2026 and P025 seed 7), compiled
   with their recorded seeds, **When** the compiled score is decompiled and the plan compiled again with the same seed,
   **Then** the note events are identical as in scenario 1 (before this feature these two plans lost 8 notes in total).
3. **Given** a score with overlaps, **When** it is decompiled, **Then** the report contains exactly one
   `mgl.decompile.overlap` diagnostic of severity note that states the number of moved notes and names every overflow
   lane track, and no diagnostic says notes were dropped.
4. **Given** a score with overlaps, **When** it is decompiled, **Then** each overflow lane track has the same role,
   channel and program as its original track, contains only notes (controller changes and pitch bends stay on the
   original track), and no two notes of the same pitch overlap within any single track of the plan.
5. **Given** a score without same-pitch overlaps (for example the existing generated songs, compile fixtures and random
   compositions without overlaps), **When** it is decompiled, **Then** the plan text and report are byte-identical to the
   output before this feature (no overflow lane, no `mgl.decompile.overlap`).
6. **Given** the existing decompile test suite (exposed as the ctest `mgl.decompile`), **When** it runs after this
   feature, **Then** it passes; any expected output that changes because its input has overlaps (the rich fixture) is
   updated with an explicit version note naming MG-665.
7. **Given** a score with overlaps on two different tracks, **When** it is decompiled, **Then** the overflow lanes come
   after all original tracks in the plan, the original tracks keep their positions and names, and the decompile result
   lists each lane with the index of its original track, so folding the lanes back gives one track per original track.
8. **Given** the lossless note-event comparison and an overlap fixture, **When** one note event is removed from or one
   extra note event is added to the roundtrip result, **Then** the comparison reports a difference (the check is not
   vacuous), while the default comparison that ignores same-pitch overlaps stays available unchanged.

### Edge Cases

- An original track name already ends in `_overlap`, or another track is already named `<track>_overlap`: overflow lane
  names stay valid, unique MGL identifiers (a numeric suffix is added) and the rename is not reported as a loss.
- More than two notes of one pitch overlap at the same time: as many overflow lanes as needed are created
  (`<track>_overlap`, then a uniquely suffixed second lane), each lane free of same-pitch overlaps.
- Two notes with identical start, pitch and duration (exact duplicates): both are kept, one in an overflow lane.
- An overlapping note that is otherwise unrepresentable (for example out-of-range velocity) is still reported as
  `mgl.decompile.unrepresentable`, as before; only the overlap reason for dropping is removed.
- A locked track or locked notes: lock reporting is unchanged (`mgl.decompile.lock`); overflow lanes carry no lock.
- MIDI input (`mgl decompile FILE.mid`): the same lane behaviour applies to the imported score.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The decompiler MUST NOT drop a note because it overlaps an earlier note of the same pitch on the same track.
- **FR-002**: Each such note MUST be placed in an overflow lane of its track: a sibling track with the same role, channel
  and program, named `<track>_overlap` (made a valid, unique MGL identifier when needed). Additional lanes are created
  only when a note overlaps same-pitch notes in every existing lane of that track.
- **FR-003**: A note MUST go to the first lane (original track first, then its overflow lanes in creation order) in which
  it does not overlap a note of the same pitch; notes are considered in the existing deterministic order (start, pitch,
  note id).
- **FR-004**: Overflow lanes MUST contain only notes; controller changes and pitch bends MUST stay on the original track.
- **FR-005**: Overflow lane tracks MUST appear after all original tracks in the plan, in the order of their original
  tracks, so the original tracks keep their positions and names.
- **FR-006**: The decompile result MUST record, for each overflow lane, its plan track name and the index of the
  original score track it belongs to, so tools and tests can fold lanes back onto their tracks.
- **FR-007**: The diagnostic `mgl.decompile.overlap` MUST keep its code, become severity note, state the number of moved
  notes and name every overflow lane; it MUST NOT say that notes were dropped. Its first score path stays the first moved
  note.
- **FR-008**: For inputs without same-pitch overlaps the plan, report and every other result field MUST be unchanged
  (recorded fixture hashes of such inputs stay valid).
- **FR-009**: compile(decompile(x)) MUST give, for every original track, the same multiset of note events (start,
  duration, pitch, velocity, articulation) as x when the overflow lanes are folded onto their tracks.
- **FR-010**: The roundtrip comparison used by tests MUST be able to compare note events without dropping same-pitch
  overlaps (a lossless mode), while the existing comparison behaviour stays available unchanged.
- **FR-011**: The change MUST stay in the Qt-free core, add no new MGL language construct, add no new diagnostic code,
  no new CLI exit code, and no network or provider access.
- **FR-013**: The feature MUST make zero outbound connections and no provider call (0 USD); decompile stays offline and
  deterministic (same input, same plan text).
- **FR-012**: The ctest `mgl.r6_decompile_overlap_lossless` MUST fail when any note event on the overlap fixtures is lost
  or added, and the ctest `mgl.decompile` MUST run the existing decompile tests.

### Key Entities

- **Overflow lane**: a plan track holding notes moved out of an original track because of same-pitch overlap; same role,
  channel and program as its original track; name `<track>_overlap` (uniquely suffixed if needed); notes only.
- **Note event**: (start tick, duration ticks, pitch, velocity, articulation) of one note; compared as a multiset per
  original track including its overflow lanes.
- **Overlap fixtures**: the planted overlap score and the two X8 plans copied from the MG-286 recorded Qwen evidence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted overlap fixture, 0 note events are lost and 0 added after decompile and compile.
- **SC-002**: On the two X8 plans, 0 note events are lost and 0 added (previously 8 lost).
- **SC-003**: 100% of the existing decompile tests pass; every changed expected output carries a version note naming MG-665.
- **SC-004**: For inputs without overlaps, decompiled plan text is byte-identical before and after the feature (checked on
  the generated-song, compile-fixture and random-composition cases of the existing suite).
- **SC-005**: Both named ctests pass in the Release test preset: `mgl.r6_decompile_overlap_lossless` and `mgl.decompile`.

## Assumptions

- "Note event" means the note fields the roundtrip comparison already uses (start, duration, pitch, velocity,
  articulation); channel, role and program are compared per track and are identical between a track and its lanes.
- MIDI export of a plan with overflow lanes on the same channel can still produce same-pitch overlaps on one channel; how
  MIDI export handles those is reported by the existing export fidelity report (MG-648) and is out of scope here.
- The X8 plans are copied from `.autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/` with their sha256
  recorded; they are recorded model output used only as test input (no provider call).
- Overlap handling in MGL transactions (`replaceRegion` dropping fresh notes that clash with remaining same-pitch notes)
  is outside this feature and is listed as a known issue.
- Offline only, zero outbound connections, 0 USD.
