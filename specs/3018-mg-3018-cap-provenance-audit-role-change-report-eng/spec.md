# Feature Specification: Role change report with changed bars, author and accept state

**Feature Branch**: `feat/r7-g135-roles` (group R7-G135, slot 3)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3018 (capability provenance-audit, role-change-report; full review bundle CX012-0009). AC-1: "each role
lists changed bars, author and accept state; oracle: pass when 'each role lists changed bars, author and accept state'
holds; planted run where it does not (test must reject)".

Terms used here:
- **Role change**: one note edit a role proposed for the song (notes added, removed or modified), in the shape of a
  role result's note patch.
- **Author**: who wrote the change: a named model, the offline engine, a mock, or the person.
- **Accept state**: what happened to the change: pending, accepted, partial (some of it accepted) or declined.
- **Changed bar**: a bar (counted from 1, using the song's meter) where the change adds, removes or moves a note.

## Clarifications

### Session 2026-12-22

Autonomous run (owner's standing rule: routine reversible choices take the recommended default; recorded here).

- Q: Which track does a modified or removed note count for? → A: The base song track that holds the note (a note patch
  cannot move a note between tracks); an added note counts for the track it names.
- Q: Is an added note on a track the base song does not have refused? → A: No: the report is read only and names the
  track as given; whether the track may be written is the ingestion check's job, not the report's.
- Q: Does an empty author text count as recorded? → A: No: an empty or missing author is shown as `not_recorded`.
- Q: May one role's changes have different authors? → A: Yes: author and accept state belong to each change; the role
  entry does not merge them.
- Q: What is the text line of a change? → A: "<role> change <n>: bars <b1, b2 | none>, tracks <t1, t2 | none>, author
  <author>, <accept state>", n counting the role's changes from 1.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each role lists its changed bars (Priority: P1)

After an AI session, the musician opens the change report and sees, for every role, the bars it changed, so the work
of each role can be found and checked in the piano roll.

**Why this priority**: Without the bars the report cannot be audited; it is the core of the acceptance.

**Independent Test**: A planted base song and four role changes; every change lists the expected bars and tracks.

**Acceptance Scenarios**:

1. **Given** a change adding a note at the start of bar 3, **When** reported, **Then** its changed bars are [3].
2. **Given** a change removing a note in bar 2 and modifying a bar-5 note's velocity, **When** reported, **Then** its
   changed bars are [2, 5].
3. **Given** a change moving a note from bar 1 to bar 4, **When** reported, **Then** its changed bars are [1, 4] (old
   and new position).
4. **Given** a song in 3/4 then 4/4, **When** a note is added after the meter change, **Then** its bar is counted with
   the song's meter, not a fixed bar length.
5. **Given** a role with two changes, **When** reported, **Then** the role also lists the union of their bars, sorted
   and without duplicates.

---

### User Story 2 - Each role lists author and accept state (Priority: P1)

The report shows who wrote each change and whether it was accepted.

**Acceptance Scenarios**:

1. **Given** changes by a named model (accepted), the offline engine (declined), a mock (pending) and the person
   (partial), **When** reported, **Then** each change shows that author and that accept state.
2. **Given** a stored change without an author or accept state, **When** reported, **Then** that field shows
   `not_recorded`; the change is not refused and nothing is guessed.
3. **Given** an accept state that is not one of the four known values, **When** read, **Then** the change is refused
   with a named error.

---

### User Story 3 - A wrong report is rejected (Priority: P1)

The guard of this feature rejects a planted report that takes a moved note's bar from its new position only, one that
drops the author, and one that shows every change as accepted.

**Acceptance Scenarios**:

1. **Given** each planted report, **When** the oracle runs, **Then** it is rejected and printed as caught.

### Edge Cases

- A change that edits only a note's velocity or pitch lists that note's bar once.
- A note that spans a bar line counts only in the bar where it starts.
- An empty change (no edits) lists no bars and is still reported with its author and accept state.
- A change that names a note id not in the base song is refused with a named error naming the role and the id.
- Roles are listed in the order of their first change; a role's changes keep their given order.
- An added note on a track the base song does not have is reported with that track name (not refused).
- An empty author text is shown as `not_recorded`, like a missing one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST list every role in the order of its first change, and for each change its changed bars
  (1-based, ascending, unique), its changed tracks (ascending, unique), its author and its accept state.
- **FR-002**: A changed bar MUST be the start bar of each added note, of each removed note, and both the old and the new
  start bar of each modified note (equal bars once), computed with the song's meter.
- **FR-003**: Each role MUST also list the union of the changed bars of its changes.
- **FR-004**: A missing author or accept state MUST be shown as `not_recorded` (old route); an unknown accept state, a
  missing role name or a malformed patch MUST be refused with a named error.
- **FR-005**: A modified or removed note id that is not in the base song MUST be refused with a named error naming the
  role and the id.
- **FR-006**: The report MUST be JSON with the schema literal `mg.role_change_report/1` and a text line per change:
  "<role> change <n>: bars <list | none>, tracks <list | none>, author <author>, <accept state>".
- **FR-009**: A modified or removed note MUST count for the base track that holds it; an added note for the track it
  names.
- **FR-007**: The report MUST change no song and make no provider call (read and analyze only).
- **FR-008**: The test `orchestration.role_change_report` MUST check FR-001..FR-006 on planted changes and reject the three
  planted reports of User Story 3, printing each as caught.

### Key Entities

- **Role change**: role, author (optional), accept state (optional), note patch.
- **Change entry**: changed bars, changed tracks, author, accept state.
- **Role entry**: role, its change entries, union of changed bars.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted changes list exactly the expected bars, tracks, author and accept state.
- **SC-002**: A stored change without author or accept state is reported (0 refusals) with `not_recorded`.
- **SC-003**: Each of the 3 planted wrong reports is rejected (3 of 3).
- **SC-004**: The base song is byte-identical before and after the report.

## Assumptions

- The changes come from role results already recorded (MG-2826 work record, proposal review); collecting them from the
  workspace store and showing the report in the studio window are outside this feature (the window part is slot 8's,
  reported as a split).
- No CLI command or MCP tool is added; the schema literal is new and listed in the interface index.
