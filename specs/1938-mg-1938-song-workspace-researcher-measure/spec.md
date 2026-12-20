# Feature Specification: Locality and fault recovery counts for the song workspace

**Feature Branch**: `feat/g008-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1938 (ledger acceptance, verbatim): "AC-1: Locality: the number of notes outside the edit's declared tracks and
bars that differ from the base, expected 0 and reported as a count. Fault recovery: recovered over injected faults across
the named tests/fault fixtures, with the denominator. Both are by-construction secondary measures, never quality or
user-outcome claims"

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: What is a note's bar? → A: The 1-based bar of its start, in the song's own time map (the same numbering the
  workspace uses for edit footprints).
- Q: How is a note matched between base and result? → A: By its stable note id; a note whose id is only in one of the
  two is added or removed.
- Q: When does a fault count as recovered if a fixture runs several faults in one check? → A: Every fault injected in a
  check that passed counts as recovered; in a failed check every fault it injected counts as not recovered
  (conservative).
- Q: Where do the fault fixtures leave their counts for the tally? → A: One small record per fixture in the build's own
  test folder, cleared before the fixtures run; nothing is committed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Count changes outside an edit's declared scope (Priority: P1)

A researcher describing how the workspace behaves needs a number: when an edit or a batch of parallel role jobs declares
which tracks and bars it will change, how many notes outside that declared scope ended up different from the base song?
The expected answer is 0, reported as a count with the number of notes outside the scope as the denominator.

**Why this priority**: it is the first half of the acceptance and needs no slow fixtures.

**Independent Test**: run the fixture edits (a person's edit and parallel role batches with declared scopes) and read the
reported count; a planted change outside the declared scope is counted.

**Acceptance Scenarios**:

1. **Given** a parallel role batch of two jobs, each declaring its tracks and bars, **When** the merged result is
   compared with the base, **Then** the count of changed notes outside the declared scopes is 0, reported with the number
   of outside notes.
2. **Given** a person's edit of one note declared as its track and bar, **When** the next version is compared with the
   base, **Then** the count is 0 of N.
3. **Given** a result with one note changed outside every declared scope (planted), **When** it is measured, **Then**
   the count is 1 and the note is named.

---

### User Story 2 - Tally fault recovery across the fault fixtures (Priority: P2)

The same researcher needs "recovered over injected" across the five named fault fixtures (crash before dispatch, after
dispatch, after candidate, during approval, during manual edit), with the denominator, so the fault work is reported as a
count and not as a claim.

**Why this priority**: it reuses slow fixtures that already run in every gate; the tally only collects their counts.

**Independent Test**: run the five fault fixtures and the tally check; it lists each fixture's injected and recovered
faults and the total.

**Acceptance Scenarios**:

1. **Given** the five fault fixtures have run, **When** the tally check runs, **Then** it reports each fixture's
   recovered and injected counts and the total "recovered R of injected I", with I greater than 0.
2. **Given** one fixture's record is missing or shows fewer recovered than injected, **When** the tally check runs,
   **Then** it fails and names the fixture.

### Edge Cases

- A note moved from inside the scope to outside counts as inside (its base or result position is covered).
- A note added or removed outside the scope counts as changed.
- A declared scope with no tracks covers every track in its bars; a whole-song scope covers everything (denominator 0).
- A fault fixture whose check fails counts every fault it injected in that check as not recovered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The locality measure MUST count notes whose base and result positions both lie outside every declared scope
  (tracks and bars) and that differ between base and result (added, removed or any note field changed), and report the
  number of such outside notes as the denominator.
- **FR-002**: The locality measure MUST list each counted note (track, bar, what changed), at most 20 listed.
- **FR-003**: The locality check MUST run over at least three fixture edits (a person's edit, a batch of two parallel
  jobs, a batch of one job) and expect 0, and over one planted out-of-scope change and expect exactly 1.
- **FR-004**: Each of the five fault fixtures MUST record its injected and recovered fault counts for the run.
- **FR-005**: The tally check MUST report recovered over injected per fixture and in total, fail when a fixture's record
  is missing, injected is 0, or recovered is below injected, and run after the five fixtures.
- **FR-006**: Both outputs MUST state that they are secondary by-construction measures, not quality or user-outcome
  claims.

### Key Entities

- **Declared scope**: tracks (empty = all) and a bar range, or the whole song.
- **Locality count**: changed outside notes, outside notes (denominator), listed examples.
- **Fault record**: fixture name, injected, recovered.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every fixture edit reports 0 changed outside notes with a denominator above 0; the planted change reports 1
  (test `backlog.cap_0392.ac01_locality_count`).
- **SC-002**: The tally reports 5 fixtures, injected above 0 and recovered equal to injected
  (test `backlog.cap_0392.ac01_fault_recovery_tally`).
- **SC-003**: Both outputs carry the secondary-measure label.

## Assumptions

- Fault "recovered" means the fixture's own checks after the reopen passed for that injected fault; the fixtures are the
  oracle (MG-558..MG-562). Process-kill evidence only, as those fixtures already state.
- The tally runs wherever the five fixtures run (every product gate); it does not re-run them on its own.
- Merged backlog id MG-1937 (interference and conflict counts) is not carried here: carriage waits for the mg_ledger
  merged-state tooling (MERGE-PLAN step 1).
