# Feature Specification: Warn when the harmony changed under a prepared part

**Feature Branch**: `feat/b1000-workspace-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1623 (ledger AC-5): "Committing a part that was prepared against harmony that has since changed warns the
person and names the changed bars. Fail: the part commits silently over the new harmony."

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: May the person commit the part anyway after the warning? â†’ A: No. The existing out-of-date refusal stays; they make a
  new proposal (or re-prepare it, MG-1633, when nothing it read has changed).
- Q: Does a key change before the part's first bar count? â†’ A: Only in the bars of the part: a changed key that still
  applies there is named there, earlier bars are not listed.
- Q: Which bars does a whole-song result have? â†’ A: From its first to its last changed note; the declared bars are used
  when a proposal has them.
- Q: Is a meter, form or note change reported too? â†’ A: No. This feature warns about harmony; other changes keep the
  general message.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that the chords moved (Priority: P1)

A musician has a proposed bass and drum part waiting. Before accepting it they change some chords. On Accept the part is
refused, as today, and the studio now also says that the harmony under the part changed, and in which bars.

**Why this priority**: today every change gives the same general message, so the person cannot tell a harmless edit from
one that makes the part wrong.

**Independent Test**: prepare a part over four bars, change the chord of bar 3, accept.

**Acceptance Scenarios**:

1. **Given** a waiting part over bars 1-4, **When** the chord in bar 3 changes and the person accepts the part, **Then** the
   song stays unchanged and the message says the harmony changed and names bar 3.
2. **Given** a waiting part over bars 1-4, **When** the key changes from bar 2 on and the person accepts, **Then** the
   message names the key and bars 2-4.
3. **Given** a waiting part over bars 1-2, **When** only the chord in bar 4 changes and the person accepts, **Then** the
   part is still refused as out of date, without a harmony warning.
4. **Given** a waiting part, **When** a chord is changed and changed back and the person accepts, **Then** the part is still
   refused as out of date, without a harmony warning.

### User Story 2 - The same warning at the other approvals (Priority: P2)

A musician approves a change of a composer session, or applies a register layout, after the chords changed.

**Why this priority**: those two windows use the same out-of-date refusal and left the person equally uninformed.

**Independent Test**: prepare each, change a chord in its bars, approve.

**Acceptance Scenarios**:

1. **Given** a composer session with a waiting change, **When** a chord in its bars changed and the person approves,
   **Then** nothing is applied and the note names the changed bars.
2. **Given** a composer session restored from disk, **When** the same happens, **Then** the same warning is given.
3. **Given** an open register planner with a proposal, **When** a chord changed and the person applies it, **Then** nothing
   is applied and the message names the changed bars.
4. **Given** a candidate waiting in the Approvals tab, **When** a chord in its bars changed and the person approves it,
   **Then** nothing is applied, and both the item and the refusal name the changed bars.

### Edge Cases

- Only the key changed, no chord: the warning names the key and its bars.
- The prepared result changes no note: there is no part whose harmony could have moved, so no warning.
- The song is opened without a song workspace: the warning works the same way.
- The project is read-only: nothing can be accepted, and the refusal is the existing one.
- The version the change was prepared on can no longer be read (restored session): the existing refusal is shown without
  a harmony warning; nothing is guessed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When accepting a part is refused because the song changed, the studio MUST compare the chords and the key
  of the version the part was prepared on with those of the current song, in the bars of the part only.
- **FR-002**: When they differ, the refusal MUST say that the harmony under the part changed and MUST name what changed
  (chords, key) and every changed bar, counted from 1.
- **FR-003**: When they do not differ, the refusal MUST be the existing one, word for word.
- **FR-004**: The warning MUST NOT commit, store or change anything, and MUST NOT weaken the existing refusal of an
  out-of-date part: its code and the stored format stay as they are.
- **FR-005**: The warning MUST appear when accepting a Develop idea proposal, approving a composer session change (running
  or restored), applying a register layout and approving a candidate in the Approvals tab (there the waiting item names
  the bars too).
- **FR-006**: The comparison MUST use the same rules for "changed" as the existing proposal context check.
- **FR-007**: The warning MUST be part of the status text that keyboard and screen reader users already reach.

### Key Entities

- **Part bars**: from the first to the last bar in which the prepared result differs from the version it was prepared
  on, or the declared bars of a proposal.
- **Harmony finding**: what changed (chords or key) and the bars.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every scenario above the number of stored versions after the refusal equals the number before it.
- **SC-002**: The named bars equal the changed bars inside the part in all planted cases: 0 missing, 0 extra.
- **SC-003**: 0 harmony warnings when no chord or key in the part's bars differs.
- **SC-004**: 5 of 5 approval paths of FR-005 give the warning (Develop idea, running session, restored session, register
  planner, Approvals tab).

## Assumptions

- Accepting a part over changed harmony is already impossible (the out-of-date refusal); this feature adds the reason.
- The record's test name `backlog.cap_0225.ac05_stale_harmony_warning` is used for the new check.
- Left out: the composer workbench, the song text editor and candidate promotion. They compile or merge the whole song
  text or score with their own preview, conflict list or chord text, and do not use this approval path.

## Dependencies

The proposal context rules of MG-1238.
