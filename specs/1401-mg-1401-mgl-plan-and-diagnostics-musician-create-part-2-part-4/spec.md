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

- Q: Should a FOLLOW or THEME the compiler cannot realise be refused with an error, or accepted with a warning? → A: Accepted with the warning `mgl.compile.no_effect`. Refusing it would make documents that were valid invalid, which the MGL versioning contract (docs/mgl/grammar/versioning.md, rule 1 and Known breaks) treats as a major change that needs `MGL 2`, a migration step and an owner decision. The AC's fail condition (a construct reported only by a note, or not at all) is closed by the warning; an error refusal stays a later owner choice (see Assumptions). Reversible lead decision under the autonomous-run rule.
- Q: Does GENRE count as an unrealised construct? → A: No; GENRE is realised as song metadata (`mgl.genre`, MG-1396) and as the engine and instrument defaults of tracks that name none (MG-3763), so it keeps its `mgl.compile.unrealized` note.
- Q: What happens to a saved song whose stored plan has such a construct? → A: Nothing changes in it; its notes are identical and the next validate or compile shows the warning.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan never silently ignores what the musician wrote (Priority: P1)

A musician (or the in-app AI) writes a plan with `FOLLOW TRACK BASS` on an arpeggio, or a `THEME` beside an `ENGINE`. Today the plan compiles, the instruction does nothing, and only an informational note says so, which the studio and the CLI do not show as a problem. After this feature each such construct raises a warning that names the construct, its location and a repair, at the same level as every other directive that changes nothing.

**Independent Test**: Compile planted plans, one per construct, and check the warning code, severity and path of each, and that the notes are identical to the same plan without the construct.

**Acceptance Scenarios**:

1. **Given** a plan with `TRACK ARP { ENGINE arp_up; FOLLOW TRACK BASS }`, **When** it is validated or compiled, **Then** the warning `mgl.compile.no_effect` names the FOLLOW at `/tracks/<i>/follow` with a hint to remove it, and the notes equal those of the plan without it.
2. **Given** a track with both `ENGINE` and `THEME` (or an `IN` block with both), **When** compiled, **Then** the same warning names the THEME at its `theme` path.
3. **Given** an ENGINE track with `FOLLOW HARMONY` naming a harmony that a section the track plays does not use, or with `SNAP`/`TRANSPOSE`, **When** compiled, **Then** the same warning names the FOLLOW.
4. **Given** an ENGINE track with `FOLLOW HARMONY` (no name, or the name of the harmony every section it plays uses, and no mode), **When** compiled, **Then** no diagnostic is reported for it, because the engine notes do follow that harmony, and the notes are identical to the plan without the FOLLOW.

### User Story 2 - Every construct that changes nothing is a warning, never a bare note (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a harmony with `VOICING DROP2` and no chord-playing track with room, **When** compiled, **Then** the warning `mgl.compile.no_effect` names the harmony's VOICING (unchanged MG-1518 behaviour) and no `mgl.compile.unrealized` diagnostic is emitted for it.
2. **Given** a `PHRASE` that no track plays, **When** compiled, **Then** the warning `mgl.compile.no_effect` names the phrase (it was a note before).
3. **Given** the diagnostic registry, **When** it is read, **Then** `mgl.compile.no_effect` is described as emitted (VOICING without room, CADENCE not realised, the constructs above and the MG-637 directive cases), not as dead.

### Edge Cases

- `GENRE` keeps its `mgl.compile.unrealized` note; it is the only construct left on that code.
- Each construct is reported once per occurrence (each track, each `IN` block) at its own path, in plan order.
- `FOLLOW HARMONY` on a THEME track (MG-620) is unchanged.
- A track with neither ENGINE nor THEME plays nothing; a `FOLLOW HARMONY` on it gets no extra warning (its `mgl.compile.empty_track` note already says the track is empty).
- No compiled note changes for any plan, so no corpus outcome changes; the diagnostic change is recorded in the versioning record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compiler MUST report, with the warning `mgl.compile.no_effect` (message naming the construct, location, JSON path, hint), every `FOLLOW TRACK`, every `THEME` beside an `ENGINE` in the same track or `IN` block, and every `FOLLOW HARMONY` on an ENGINE track that names a harmony not used by every section the track plays or that gives `SNAP` or `TRANSPOSE`.
- **FR-002**: An ENGINE track's `FOLLOW HARMONY` without a mode whose harmony (default `main`) is the harmony of every section in which the track plays ENGINE material (a section without a HARMONY item plays `main`), and that plays no THEME in any section, MUST compile with no diagnostic for the FOLLOW.
- **FR-003**: A `PHRASE` that no track plays MUST be reported with the warning `mgl.compile.no_effect` instead of a note.
- **FR-004**: After this change the only construct reported with `mgl.compile.unrealized` MUST be `GENRE`.
- **FR-005**: The diagnostic registry entry of `mgl.compile.no_effect` MUST describe it as emitted; the grammar coverage text and grammar export MUST list `mgl.compile.no_effect` where they list the codes of FOLLOW and THEME; generated files are regenerated with their writers.
- **FR-006**: Compiled notes MUST be byte-identical to before for every plan.
- **FR-007**: The change MUST be recorded in the MGL versioning record ("Recorded behaviour changes") with a version-corpus note.
- **FR-008**: The test `mgl.compile.no_silent_recorded_only` MUST plant one plan per construct (FOLLOW TRACK, THEME beside ENGINE in a track and in an IN block, FOLLOW HARMONY with an unused harmony and with a mode, a matching FOLLOW HARMONY, VOICING without room, an unplaced PHRASE, GENRE) and check code, severity and path, that no construct other than GENRE carries `mgl.compile.unrealized` or only a note, and that the notes equal those of the plan without the construct.

### Key Entities

- **No-op construct**: a plan statement that changes no note in this plan (one the compiler cannot realise, or one that has nothing to act on); reported as the warning `mgl.compile.no_effect`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 plan constructs other than GENRE are accepted with only a note-level report or none (planted test, 9 cases).
- **SC-002**: 100% of the warnings name the construct, its path and a repair.
- **SC-003**: Every plan compiles to byte-identical notes before and after the change (the version corpus replays unchanged).

## Assumptions

- An error refusal of FOLLOW TRACK and THEME beside ENGINE is a breaking language change (versioning rule 1). If the owner wants it, it is a later feature with `MGL 2` and a migration that drops the construct with a `mgl.migrate.*` note.
- Realising `FOLLOW TRACK` would need a musical rule that the language does not define; it is out of scope.
- The language version stays `MGL 1`; the grammar is unchanged (diagnostic code lists are editorial, rule 3).
