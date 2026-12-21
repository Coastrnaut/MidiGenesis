# Feature Specification: After a local repair the global checks run again on the whole song

**Feature Branch**: `feat/g-task-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2188, AC-1: "re check whole song after local repair: global checks rerun after repairs. Test
backlog.cap_0550.ac01_re_check_whole_song_after_local_repa [fail: Only the repaired span rechecked.]"

## Background

An autonomous run on a draft (`studio auto run`) finds a failed check, repairs the bars where it fails, and goes on. A
repair of 4 bars can break something elsewhere: the tempo, the length, another track's bars.

- **Local repair**: a new version of the song made to fix one failed check at a named track and bar span.
- **Global checks**: every hard check of the run, wherever it applies: the brief's stated fields (tempo, metre, key,
  length, sections), the chord fit of every track, and every located limit of the run.
- **Re-check**: running all global checks on the repaired song before it is kept.

The run already re-checks the song (MG-758), and the ledger's review marked this ask as covered. No test proves it from the
command line, for a break outside the repaired bars, with "only the repaired span" as the planted fault. This feature is
that proof.

## Clarifications

### Session 2026-12-21

- Q: Which checks are "global checks"? → A: All hard checks of the run: brief fields, chord fit per track, located limits
  (Background, FR-001).
- Q: Must a repair be refused when it breaks nothing but does not improve the song? → A: It is not kept either, but as "not
  better", not as a broken check; that rule of MG-758 stays (FR-004).
- Q: Does the log need a new field? → A: No; the check step after each repair already lists every check (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repair that harms another place is not kept (Priority: P1)

A person starts an autonomous run and reads its log. After each repair the log shows all global checks for the repaired
song. A repair that fixes its own bars and breaks other bars is refused, and the log names what broke.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: run three authored offline scripts from the command line and read the logs.

**Acceptance Scenarios**:

1. **Given** a repair that fixes its own bars and breaks a limit on another track in other bars, **When** the run ends,
   **Then** the repair is refused, the log names the broken check, and the draft still holds the version before the repair.
2. **Given** a repair that fixes its own bars and moves the tempo, **When** the run ends, **Then** it is refused and the log
   names the tempo.
3. **Given** a repair that fixes its own bars and breaks nothing, **When** the run ends, **Then** it is kept, and the log
   holds the result of every global check for the kept version.
4. **Given** a log in which the checks after a repair cover only the repaired track and bars, **When** the test reads it,
   **Then** the test fails.

### Edge Cases

- The repair produces no song (refused or malformed): there is nothing to check; the log says why.
- A check that failed before the repair and still fails: it is listed, and it is not counted as broken by the repair.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After every repair that produces a song, all global checks of the run MUST run again on the whole repaired song
  before the song is kept.
- **FR-002**: The log MUST hold, for each repaired song, the result of every global check that was run on the first version,
  under the same names.
- **FR-003**: A repair that breaks a check which held before MUST be refused, the log MUST name each broken check, and the
  draft MUST keep the earlier version.
- **FR-004**: A repair that breaks nothing and improves the song MUST be kept.
- **FR-005**: The proof MUST read the log that a person can read, and MUST reject a log whose checks after a repair cover only
  the repaired span.

### Key Entities

- **Run log**: the ordered steps of a run; a repair step, then a check step with one result per global check, then a
  re-check step with the names of broken checks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 3 of 3 runs every repaired song has a result for 100% of the global checks.
- **SC-002**: 2 of 2 harmful repairs are refused with the broken check named; 1 of 1 harmless repair is kept.
- **SC-003**: 3 of 3 planted logs fail the proof: only the repaired span checked, no re-check step, a broken check kept.

## Assumptions

- The runs are offline with authored replies; no model is called.
- Taste measures such as seam values are recorded and are no reason to refuse; that is the rule of MG-758 and stays.
- Other local repairs (chart repair) already compare the whole text before and after; they are not part of this proof.
