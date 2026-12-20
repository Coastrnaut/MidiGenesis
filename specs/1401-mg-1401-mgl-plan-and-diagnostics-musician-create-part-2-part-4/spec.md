# Feature Specification: No silent recorded-only MGL constructs (MG-1401)

**Feature Branch**: `feat/g010-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-1401 (CAP-0106 part 4, MGL compiler, recorded-only constructs). AC-4: Every plan construct the compiler does not realise (VOICING today, and FOLLOW or THEME where reported unrealised) either changes the compiled notes or is refused with an error diagnostic; no construct is accepted with a note-level report only, and `mgl.compile.no_effect` is either emitted for a no-op construct or removed from the registry. Test `mgl.compile.no_silent_recorded_only` [fail: VOICING is accepted, changes no notes, and only the informational `mgl.compile.unrealized` note or nothing is reported].

## Starting point (2026-12-19, main 30478fb939)

- `VOICING` is realised since MG-1518: it reshapes the chords of chord-playing ENGINE tracks, and when no chord has room it warns `mgl.compile.no_effect`.
- The compiler still reports these constructs with the note-level code `mgl.compile.unrealized` and compiles them as if they were absent:
  1. `FOLLOW HARMONY` on an ENGINE track ("engines follow the plan harmony");
  2. `FOLLOW TRACK t` on any track;
  3. `THEME` on a track (or in an `IN` block) that also has an `ENGINE` ("THEME is ignored");
  4. `GENRE` (recorded with the song, MG-1396);
  5. a `PHRASE` that no track plays.
- The diagnostic registry still describes `mgl.compile.no_effect` as dead ("no code in src/mgl emits it"), which is wrong.

## Clarifications

### Session 2026-12-19

- Q: Should a FOLLOW or THEME the compiler cannot realise be refused with an error, or accepted with a warning? → A: Refused with the error `mgl.compile.unrealized_refused` (the AC's wording); only constructs that can act in general but change nothing in this plan (VOICING without room, an unplaced PHRASE) are warnings (`mgl.compile.no_effect`).
- Q: Does GENRE count as an unrealised construct that must be refused? → A: No; GENRE is realised as song metadata (`mgl.genre`, MG-1396) and asks for no note change, so it keeps its `mgl.compile.unrealized` note.
- Q: What happens to a saved song whose stored plan has a construct that is now refused? → A: The saved composition is untouched and still opens; only the next validate or compile of that plan reports the error, so the person or the AI repairs the plan before the next commit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan never silently ignores what the musician wrote (Priority: P1)

A musician (or the in-app AI) writes a plan with `FOLLOW TRACK BASS` on an arpeggio, or a `THEME` beside an `ENGINE`. Today the plan validates and compiles, the instruction does nothing, and only an informational note says so. After this feature such a plan is refused with an error that names the construct, its location and a repair; nothing is compiled or committed until the plan is changed.

**Independent Test**: Validate and compile planted plans, one per construct, and check each is refused with the error code at the construct's location, while the same plan without the construct compiles.

**Acceptance Scenarios**:

1. **Given** a plan with `TRACK ARP { ENGINE arp_up; FOLLOW TRACK BASS }`, **When** it is validated or compiled, **Then** it is refused with error `mgl.compile.unrealized_refused` at `/tracks/<i>/follow`, with a hint to remove the FOLLOW, and no composition is produced.
2. **Given** a track with both `ENGINE` and `THEME` (or an `IN` block with both), **When** compiled, **Then** it is refused with the same error at the `theme` path.
3. **Given** an ENGINE track with `FOLLOW HARMONY` naming a harmony that a section the track plays does not use, or with `SNAP`/`TRANSPOSE`, **When** compiled, **Then** it is refused with the same error.
4. **Given** an ENGINE track with `FOLLOW HARMONY` (no name, or the name of the harmony every section it plays uses, and no mode), **When** compiled, **Then** the compile succeeds with no `mgl.compile.unrealized` diagnostic for it, because the engine notes do follow that harmony, and the notes are identical to the same plan without the FOLLOW.

### User Story 2 - A construct that happens to change nothing is a warning, never a bare note (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a harmony with `VOICING DROP2` and no chord-playing track with room, **When** compiled, **Then** the warning `mgl.compile.no_effect` names the harmony's VOICING (unchanged MG-1518 behaviour) and no `mgl.compile.unrealized` diagnostic is emitted for it.
2. **Given** a `PHRASE` that no track plays, **When** compiled, **Then** the warning `mgl.compile.no_effect` names the phrase (it was a note before), and the compile still succeeds with the same notes.
3. **Given** the diagnostic registry, **When** it is read, **Then** `mgl.compile.no_effect` is described as emitted (VOICING without room, CADENCE not realised, unplaced PHRASE and the MG-637 directive cases), not as dead.

### Edge Cases

- `GENRE` is realised as song metadata (`mgl.genre`, read by `analyze` against the brief, MG-1396); it is not a note-level instruction, so it keeps its `mgl.compile.unrealized` note. It is the only construct left on that code.
- A refused construct is reported once per occurrence (each track, each `IN` block) at its own path, in plan order.
- `FOLLOW HARMONY` on a THEME track (MG-620) is unchanged.
- A saved song whose stored plan holds a refused construct still opens with its composition; the refusal appears at its next validate or compile.
- A track with neither ENGINE nor THEME and a `FOLLOW HARMONY` plays nothing; it keeps its `mgl.compile.empty_track` note and is not refused for the FOLLOW.
- Plans in the repository's fixtures and corpora that use a refused construct are updated (the construct removed) or their expected outputs are re-recorded, each listed in the versioning record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compiler MUST refuse, with the error `mgl.compile.unrealized_refused` (location, JSON path, hint), every `FOLLOW TRACK`, every `THEME` beside an `ENGINE` in the same track or `IN` block, and every `FOLLOW HARMONY` on an ENGINE track that names a harmony not used by every section the track plays or that gives `SNAP` or `TRANSPOSE`.
- **FR-002**: An ENGINE track's `FOLLOW HARMONY` without a mode whose harmony (default `main`) is the harmony of every section the track plays MUST compile with no diagnostic for the FOLLOW and the same notes as without it.
- **FR-003**: A `PHRASE` that no track plays MUST be reported with the warning `mgl.compile.no_effect` instead of a note.
- **FR-004**: After this change the only construct reported with `mgl.compile.unrealized` MUST be `GENRE`.
- **FR-005**: The diagnostic registry entry of `mgl.compile.no_effect` MUST describe it as emitted; the registry, grammar coverage text, grammar export and generated grammar files MUST name the new error code where they list the codes of FOLLOW and THEME.
- **FR-006**: Validation (`mgl validate`, the studio editor check and every other caller of the one plan check) MUST report the refusal before any render, because the check already runs the strict compile.
- **FR-007**: The behaviour change MUST be recorded in the MGL versioning record ("Recorded behaviour changes") with a version-corpus note.
- **FR-008**: The test `mgl.compile.no_silent_recorded_only` MUST plant one plan per construct (FOLLOW TRACK, THEME beside ENGINE in a track and in an IN block, FOLLOW HARMONY with an unused harmony and with a mode, a matching FOLLOW HARMONY, VOICING without room, an unplaced PHRASE, GENRE) and check the code, severity and whether notes are produced, and that no construct other than GENRE carries `mgl.compile.unrealized`.

### Key Entities

- **Refused construct**: a plan statement the compiler cannot realise; reported as an error with code, path, location and hint.
- **No-op construct**: a statement the compiler realises in general but that changes no note in this plan; reported as a warning.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 plan constructs other than GENRE are accepted with only a note-level report (checked by the planted test over all 9 cases).
- **SC-002**: 100% of refused constructs give a location and a hint, and 0 of them produce a composition.
- **SC-003**: Plans without any refused construct compile to byte-identical compositions before and after the change.

## Assumptions

- Refusal is preferred over inventing a meaning for `FOLLOW TRACK` (no musical rule for it exists in the plan language); realising it would be a new feature with its own MG id.
- The in-app AI and the repair turn already handle compile errors by repairing the plan, so refusing contradictory statements needs no new flow.
- The MGL language version stays `MGL 1`; the change is a recorded behaviour change, as earlier changes were.
