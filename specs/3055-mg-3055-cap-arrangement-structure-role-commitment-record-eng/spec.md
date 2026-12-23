# Feature Specification: Role commitment record with declared cross-track dependencies

**Feature Branch**: `feat/r7-g135-roles` (group R7-G135, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3055 (capability arrangement-structure, role-commitment-record; full review bundle CX011-0003). AC-1: "each
role checks declared cross-track dependencies; oracle: pass when 'each role checks declared cross-track dependencies'
holds; planted run where it does not (test must reject)".

Terms used here:
- **Role task**: one role's piece of work in a scheduled role batch (the MG-1259 role-task schedule): the role, the
  tracks it may write and its merge position (1 = merged first).
- **Commitment**: what a role task commits to before any work: the tracks it writes, its merge position and the other
  tracks it depends on (reads), for example the bass role depends on the chords track.
- **Cross-track dependency**: a track a role reads but does not write.
- **Met dependency**: the track is in the base song the batch starts from, or it is written by another role task with
  an earlier (smaller) merge position.

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: Does an unmet dependency stop the batch, or only report? → A: Only report: the verdict is not ok and the findings
  name each unmet dependency; refusing a live batch is outside this feature.
- Q: When a dependency is in the base song and also written by earlier roles, which source is named? → A: The earlier
  role with the largest merge position below the reader (the last writer before it); the base song only when no earlier
  role writes the track.
- Q: Is a dependency met when the track is in the base song but a later role rewrites it? → A: Yes, met by the base
  song: the track exists when the role runs; the later rewrite is not a finding.
- Q: In what order does the report list roles and findings? → A: By merge position, then role name; within a role, by
  the declared order of its dependencies (duplicates dropped).
- Q: Is a merge position below 1 accepted? → A: No: the record is refused with a named error (`orch.commitments.position`),
  like the schedule's merge-order rule.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each role's declared dependencies are checked (Priority: P1)

A musician runs a role batch where the bass role says it follows the chords. Before the batch runs, the record shows,
for the bass role, that the chords track is available (in the song already or written by the chords role merged
earlier), so the bass part is written against chords that exist.

**Why this priority**: A role that reads a track that is missing, or written only after it, produces a part that does
not fit the song; the acceptance asks that each role checks its declared dependencies.

**Independent Test**: A planted record of three role tasks with declared dependencies is checked; every dependency is
classed met or unmet with the reason, and the record's verdict is ok only when none is unmet.

**Acceptance Scenarios**:

1. **Given** a chords role at position 1 writing "chords" and a bass role at position 2 depending on "chords", **When**
   the record is checked, **Then** the bass dependency is met, satisfied by the chords role.
2. **Given** a melody role depending on "drums", a track in the base song, **When** checked, **Then** the dependency is
   met, satisfied by the base song.
3. **Given** a bass role at position 1 depending on "chords" written only by a role at position 2, **When** checked,
   **Then** the dependency is unmet with reason `later_writer`, naming the bass role and the chords track.
4. **Given** a role depending on a track that is neither in the base song nor written by any role, **When** checked,
   **Then** the dependency is unmet with reason `missing_track`.
5. **Given** a role depending on a track it writes itself, **When** checked, **Then** the dependency is unmet with reason
   `self_dependency`.
6. **Given** two roles at the same merge position, one depending on the other's track, **When** checked, **Then** the
   dependency is unmet with reason `later_writer` (same position does not count as earlier).

---

### User Story 2 - Stored records without dependencies replay unchanged (Priority: P1)

A record stored before this feature has no dependency field. It loads, is marked "not declared" for each such role, is
not refused and is written back unchanged.

**Independent Test**: A stored record without the field is read, checked and written again; the check reports ok with
every role not declared, and the written record equals the stored one.

**Acceptance Scenarios**:

1. **Given** a stored record whose roles have no dependency field, **When** it is checked, **Then** the verdict is ok and
   each role is marked not declared (no dependency check, no finding).
2. **Given** that record, **When** it is written back, **Then** the output equals the stored input (no field added).
3. **Given** a role with an empty dependency list, **When** checked, **Then** it is declared with no dependencies (not
   the same as a missing field).

---

### User Story 3 - A check that skips dependencies is rejected (Priority: P1)

The guard of this feature must reject a planted check that accepts an unmet dependency, counts a later writer as met, or
treats a missing field as an error.

**Independent Test**: Each planted check is run against the same fixtures and is caught.

**Acceptance Scenarios**:

1. **Given** a planted check that marks every dependency met, **When** the guard runs, **Then** it is rejected.
2. **Given** a planted check that counts any writer regardless of merge position, **When** the guard runs, **Then** it is
   rejected.
3. **Given** a planted check that refuses a record with a missing dependency field, **When** the guard runs, **Then** it
   is rejected.

### Edge Cases

- A dependency listed twice is checked once (duplicates are reported as one entry).
- Track names are compared exactly (case-sensitive), the way the schedule compares them.
- A role task that writes every track (empty write list) satisfies a later role's dependency on any track.
- A malformed record (not an object, a role without a name, a dependency that is not text, a merge position below 1) is
  refused with a named error, never guessed.
- A track in the base song that a later role rewrites still meets the dependency (the base song is named).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record MUST hold, per role task, the role, its write tracks, its merge position and, when declared, its
  cross-track dependencies.
- **FR-002**: The check MUST class every declared dependency of every role as met (by the base song or by a role task with
  a smaller merge position, naming the last such writer before the reader, else the base song) or unmet with exactly one reason: `missing_track`, `later_writer` or
  `self_dependency`, chosen in the order `self_dependency` (the role writes the track itself), then `later_writer` (only
  writers at the same or a later position), then `missing_track` (no writer and not in the base song).
- **FR-003**: Each unmet dependency MUST give one finding naming the role and the track; the verdict is ok only when there
  is no finding. The check reports only; it does not refuse or run a batch. Roles are listed by merge position, then
  role name.
- **FR-004**: A role without the dependency field MUST be marked not declared and checked no further; the record MUST be
  written back without adding the field (stored records replay unchanged).
- **FR-005**: A malformed record MUST be refused with a named error.
- **FR-006**: The record and the check report MUST be JSON with the schema literal `mg.role_commitments/1`.
- **FR-007**: The feature MUST make no provider call, network connection or spend and change no song (read and analyze
  only).
- **FR-008**: The test `orchestration.role_commitments` MUST check FR-002..FR-005 on planted records and MUST reject the
  three planted checks of User Story 3, printing each as caught.

### Key Entities

- **Role commitment**: role, write tracks, merge position, dependencies (optional).
- **Dependency result**: track, met or unmet, satisfied by (base song or role) or reason.
- **Check report**: per role its results or "not declared", the findings, the verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of declared dependencies in the planted records are classed with the expected outcome and reason.
- **SC-002**: A stored record without dependencies is checked ok and written back byte-identical.
- **SC-003**: Each of the 3 planted faulty checks is rejected (3 of 3).
- **SC-004**: No provider call or spend: the test runs with no network and no model.

## Assumptions

- The record sits beside the MG-1259 role-task schedule and does not change how a schedule runs; wiring the check into a
  live batch run is outside this feature.
- The base song's tracks are given to the check as a list of track names.
- No CLI command or MCP tool is added; the schema literal is new and is listed in the interface index.
