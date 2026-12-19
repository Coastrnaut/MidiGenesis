# Feature Specification: Proposal guard - dependency conflicts, instrument range, duplicate notes (MG-2166)

**Feature Branch**: `feat/w1-g029-proposal-review`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-2166 (CAP-0532, proposal review, actor system). AC-1 check semantic conflict dependency: only
dependency-conflicting proposals are refused. AC-2 refuse pitch outside instrument range: refused with range named.
AC-3 refuse proposal duplicate note field: refused in preview and apply.

## Clarifications

### Session 2026-12-18

- Q: Should the range guard also refuse a pitch outside a role-default range when the track's program is not catalogued? → A: No. Only a range that comes from the track's own program refuses (lead default, conservative: MG-3712 showed role-default fallbacks give false faults; reversible).
- Q: Does a proposal that duplicates a note already duplicated in the base (two identical untouched notes) get refused? → A: No. Only a duplicate where at least one of the two notes was added or changed by the proposal is refused; the proposal is not blamed for the base.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only proposals that really depend on each other are refused (Priority: P1)

Several roles propose changes on the same song version. The system keeps every proposal that does not depend on an
earlier kept one and refuses (defers) only those that write the same bar of the same track, touch the same note, or
read music that an earlier kept proposal changes.

**Why this priority**: refusing unrelated proposals would waste good work; keeping dependent ones would combine music
that was written against a different context.

**Independent Test**: three or more proposals on one base: one that reads a bar another kept proposal changes is
deferred naming the read dependency; one in the same bar on another track that reads nothing of it is kept; one in other
bars is kept.

**Acceptance Scenarios**:

1. **Given** proposal A changes the Bass in bar 2 and proposal B reads the Bass in bar 2 and changes the Keys there,
   **When** they are merged in order, **Then** A is kept and B is deferred with a read reason, naming A.
2. **Given** proposal C changes the Keys in bar 2 and reads nothing A changed, **When** merged after A, **Then** C is kept.
3. **Given** proposal D changes the Keys in bar 5, **When** merged after A, **Then** D is kept.

---

### User Story 2 - A note outside the instrument's range is refused with the range named (Priority: P1)

A role proposes a note that the track's instrument cannot play (for example a bass note below the electric bass's
lowest E). The proposal is refused and the message names the instrument and its range, so the person (or the role on a
repair) knows what is allowed.

**Why this priority**: an unplayable note in an accepted proposal is a musical fault the person must find by ear.

**Independent Test**: a bass track on the electric bass program; a patch adding pitch 20 is refused with a message naming
`electric_bass` and `E1..G4 (28..67)`; a patch adding pitch 28 or 67 is accepted; a modification moving a note to 68 is
refused the same way.

**Acceptance Scenarios**:

1. **Given** a track whose program is a catalogued instrument, **When** a proposal adds a note below its lowest or above
   its highest pitch, **Then** the proposal is refused with the instrument range code and a message naming the
   instrument, its lowest and highest pitch names and numbers.
2. **Given** the same track, **When** a proposal changes only the velocity of a note already outside the range, **Then**
   no range refusal is made for it (the proposal did not choose that pitch).
3. **Given** a drum track, or a track whose program is not catalogued for its role, **When** any pitch is proposed,
   **Then** no range refusal is made.

---

### User Story 3 - A duplicated note is refused in preview and in apply (Priority: P1)

A proposal that would leave two identical notes (same track, same start, same pitch) or that writes one note's fields
twice is refused when it is first checked (the preview the person sees) and again when it is applied to a later or merged
version.

**Why this priority**: duplicate notes double the sound and break edits by note; a guard only at preview time could be
bypassed by a rebase or merge.

**Independent Test**: a patch that adds a note on top of an existing note is refused at ingestion and is marked invalid
when merged with other proposals and refused when rebased onto a newer version; a patch listing one note id twice and a
note object with a repeated field are refused too.

**Acceptance Scenarios**:

1. **Given** a base note on Keys at tick 0, pitch 60, **When** a proposal adds a Keys note at tick 0, pitch 60, **Then**
   the check refuses it with the duplicate-note code naming the track, start and pitch.
2. **Given** a proposal that adds two identical notes, or moves a note onto another one, **When** checked, **Then** it is
   refused the same way.
3. **Given** a proposal that modifies one note id twice, **When** checked, **Then** it is refused as a duplicate id (the
   existing rule).
4. **Given** a proposal text whose note object repeats a field, **When** parsed, **Then** it is refused as a duplicate
   field and never reaches the song.
5. **Given** a duplicate-note proposal, **When** it is merged with other proposals on the same base, **Then** it is not
   kept (invalid, with the duplicate-note code); **When** a candidate is rebased onto a version on which it would
   duplicate a note, **Then** the rebase records a conflict naming the duplicate-note code.

### Edge Cases

- A note that the proposal removes is not a duplicate partner: replacing a note by an identical new one in the same
  proposal is allowed.
- Two identical notes that already exist in the base and that the proposal does not touch do not refuse it.
- Range checks use sounding pitch; transposing instruments are not catalogued for roles that receive role results today,
  and the catalogue's sounding range is used as-is.
- The range is taken from the track's own program only; a role-default fallback range is never used to refuse.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Concurrent proposals on one base MUST be deferred only for a write overlap, a shared note, or a read
  dependency on an earlier kept proposal; every other valid proposal MUST be kept (existing MG-365 rule, proven here).
- **FR-002**: The proposal check MUST refuse a proposed pitch (an added note, or a modification that sets the pitch)
  outside the catalogued range of the track's instrument, when that range comes from the track's own program and the
  track is not a drum track, with code `ingest.instrument_range`.
- **FR-003**: The refusal message MUST name the instrument, the proposed pitch, and the range as pitch names and numbers
  (for example "pitch 20 (G#0) is outside electric_bass E1..G4 (28..67)").
- **FR-004**: The proposal check MUST refuse a proposal after which a track holds two notes with the same start and
  pitch where at least one of them was added or changed by the proposal, with code `ingest.duplicate_note` and a message
  naming the track, start and pitch.
- **FR-005**: A note id listed more than once MUST stay refused as `ingest.duplicate`; a repeated field in one note
  object MUST stay refused at parsing (duplicate JSON field).
- **FR-006**: The same checks MUST apply when proposals are previewed (ingestion) and when they are applied to another
  version (rebase and merge), because both use the one proposal check.
- **FR-007**: Refusal messages MUST be fixed program text with numbers and names from the song, never model text.
- **FR-008**: The core stays free of the GUI toolkit and of network access.

### Key Entities

- **Proposal (note patch)**: additions, modifications and removals of notes by stable id, against one song version.
- **Instrument range**: the catalogued lowest and highest sounding pitch of an instrument, found from a track's role and
  program.
- **Refusal (issue)**: code, path into the proposal and fixed message.

## Success Criteria *(mandatory)*

- **SC-001**: In the dependency check, 100% of the dependent proposals are deferred and 100% of the independent ones
  are kept.
- **SC-002**: Every planted out-of-range pitch (below and above, added and modified) is refused with the range named;
  every pitch at the range ends is accepted.
- **SC-003**: Every planted duplicate (added on an existing note, two identical additions, a move onto a note, a twice
  listed id, a repeated field) is refused at preview, and the duplicate-note proposal is refused at merge and rebase.
- **SC-004**: The existing proposal-check and conflict-resolution tests keep passing.

## Assumptions

- AC-1 is delivered by MG-365 (pass); this feature adds its test under the ledger name and no product change for it.
- "Duplicate note field" is read as a proposal that writes one note twice (a note id listed twice, a repeated field in
  one note object) or that writes a note identical to another note of the same track (same start and pitch).
- Out-of-range notes already in the base are not refused unless the proposal sets their pitch.
