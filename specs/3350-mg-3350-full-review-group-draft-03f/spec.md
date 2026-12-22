# Feature Specification: Each edit turn is judged on the property it requested (MG-3350, DRAFT-03f)

**Feature Branch**: `feat/r7-g096-studio-cli`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-03f (pg CX014-0188, CX015-0416, CX015-0444, CX016-0055, CX016-0183, CX016-0215): per-turn edit-loop status; the no-note-change case is untested (a changed region of "none" never asserted). Source: docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b.

## Clarifications

### Session 2026-12-22

- Q: How is "the pitches rose" measured for a part in bars? → A: The mean pitch of that part's notes starting in those bars, after against before; up is met when it is higher, down when lower (recommended default).
- Q: How is a part named in a request matched to a track? → A: By the part's role name (bass, drums, lead, ...); several tracks of the role count together (recommended default).
- Q: What counts as a changed note for "notes changed"? → A: A note tuple (track, start, duration, pitch, velocity) present on one side only; the changed region is the first to last bar holding such a note (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A pitch request is met only when the pitches move (Priority: P1)

During repeated edits a musician asks to raise the bass in bars 5-8. The turn reads met only when the bass pitches in bars 5-8 rose; "notes changed" is shown beside it.

**Why this priority**: AC-1; note change alone has been taken as success.

**Independent Test**: two songs (before, after) and the request; read the turn status.

**Acceptance Scenarios**:

1. **Given** the bass in bars 5-8 raised, **When** judged, **Then** met, evidence names bars 5-8 and the mean bass pitch before and after; notes changed: yes.
2. **Given** identical notes (only plan lines reordered), **Then** not met; notes changed: no; changed region: none (a status of met or "edit applied" is rejected).

### User Story 2 - A tempo-only edit with identical notes is met (Priority: P1)

"tempo 100 to 120 from bar 9": the tempo map is 120 from bar 9 and the notes are identical.

**Acceptance Scenarios**:

1. **Given** that edit, **When** judged, **Then** met; evidence "tempo 120 BPM from bar 9 (was 100)"; notes changed: no; changed region: none (a "no progress" status because the notes are identical is rejected).

### User Story 3 - Other notes changed, the request not met (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a request to raise the bass where only the drums changed, **When** judged, **Then** not met; notes changed: yes; changed region names the drum bars (met or "edit applied" is rejected).

### User Story 4 - A loop gives one status per turn (Priority: P2)

**Acceptance Scenarios**:

1. **Given** three turns on one song (songs s0, s1, s2, s3), **When** judged, **Then** three statuses, turn n comparing s(n-1) with s(n).
2. **Given** a turn asking for a timing change, **Then** unknown, with the reason "timing is not measured".

### Edge Cases

- The part named in the request is missing before or after: unknown, reason names the part.
- The bars hold no notes of that part before or after: unknown, reason "no <part> notes in bars a-b".
- Dynamics: louder means the mean velocity of the part's notes starting in the bars rose; softer, fell.
- Structure: met when the song's bar count equals the requested count.
- Tempo: met when the tempo at the requested bar is the requested value within 0.01 BPM.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each turn MUST name one requested property: pitch (part, bars, up or down), tempo (from bar, value), dynamics (part, bars, louder or softer), structure (bar count) or timing.
- **FR-002**: The status MUST be met, not met or unknown, decided only by comparing that property before and after the turn on the realised song (notes, tempo map or bar count).
- **FR-003**: Each status MUST carry evidence text with the measured values before and after, or the reason for unknown.
- **FR-004**: Each status MUST report "notes changed: yes/no" and the changed region (bars of the changed notes, or "none"), and these MUST NOT change the status.
- **FR-005**: A loop MUST give one status per turn, each against the song before that turn.
- **FR-006**: Timing requests MUST read unknown with the reason "timing is not measured".
- **FR-007**: The check is read-only: nothing is written, nothing is sent.

### Key Entities

- **Turn request**: property kind, part, bars, direction or value.
- **Turn status**: status, evidence, notes changed, changed region.

## Success Criteria *(mandatory)*

- **SC-001**: The three draft fixtures pass and each failing fixture (met for identical notes, no progress for a tempo edit, met because other notes changed) is rejected.
- **SC-002**: The no-note-change case asserts notes changed no and changed region none.

## Assumptions

- Qt-free core function with a check; no CLI command or MCP tool is added in this item (an edit-loop surface can call it later).
- Bars are 1-based and inclusive in requests and evidence.
