# Feature Specification: shape, harmonize and restyle refuse a change that alters how region-locked bars sound

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-3937 (lock and save audit of 2026-12-22, finding 5)

## Context

A person locks bars 5 to 8 and shapes a track with `--tempo-map`. The notes in the locked bars stay, but the bars are now played at
another tempo, and the command reports success. The same happens with a pedal or an expression value that is set before the
locked bars and still holds in them. The three commands `shape`, `harmonize` and `restyle` compare notes and events inside the locked
bars only. The other commands that write a song also check how the locked bars are heard (MG-3558).

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Does `shape` still refuse its three options at once when a section is locked, although the shared check would now find it? →
  A: Yes. That refusal has its own code and text, scripts may rely on it, and it also covers a change that would be taken back before
  the section.
- Q: Which text follows the code of each command? → A: The text of the shared check, which names the lock, the bars and what would
  change. The old text listed internal names such as `region:rl1`.
- Q: `harmonize` and `restyle` never change the key or a controller. How is their check shown to work? → A: By a planted change in
  the program during the verification, recorded in the evidence; and the guard of MG-3936 sees when the check is missing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Locked bars are heard as before (Priority: P1)

A person shapes a track in a project with a region lock. A tempo, pedal or expression that would be heard in the locked bars
is refused, and the message says what would change.

**Why this priority**: locked bars that sound otherwise are not locked.

**Independent Test**: a project with a region lock on bars 5 to 8 and one run for each option.

**Acceptance Scenarios**:

1. **Given** a region lock on bars 5 to 8, **When** the person runs `shape --tempo-map` with a strategy that changes the tempo there,
   **Then** the command ends with "refused by a rule", names the lock and the tempo, and writes no file.
2. **Given** the same lock, **When** `--pedal` or `--expression` would set a value before bar 5 that still holds in it, **Then** the same
   refusal names the pedal or the controller.
3. **Given** a lock on bars, or on a track, that the change does not reach, **When** the person runs `shape` with any of the options,
   **Then** the file is written as before.
4. **Given** a lock and `shape` without the three options, **When** the notes in the locked bars do not change, **Then** the file is
   written as before.

---

### User Story 2 - The three commands follow the same rule as all others (Priority: P2)

`harmonize` and `restyle` use the same check, so a later change of theirs cannot slip past a lock.

**Why this priority**: today they change nothing that the old check misses; this keeps it so.

**Independent Test**: a planted change of the key, and of a controller, in each of the two commands.

**Acceptance Scenarios**:

1. **Given** a region lock and a planted change of the key or of a controller that holds in the locked bars, **When** `harmonize` or
   `restyle` runs, **Then** it is refused.
2. **Given** a region lock on other bars, **When** `harmonize` or `restyle` runs without a planted change, **Then** it is accepted as before.

### Edge Cases

- A tempo change that ends before the locked bars, with the old tempo back: accepted.
- The locked region covers only another track: a pedal or expression on the shaped track is accepted; a tempo change is not, because
  every track is heard at that tempo.
- The shaped track has an event exactly where the locked bars begin: that event decides, as in MG-3558.
- The lock protects notes only, not controllers: a pedal or expression value is accepted, as in MG-3558. The tempo counts for every
  kind of lock.
- `--pedal` or `--expression` replaces a value that the track had: when the old value was heard in the locked bars and the new one
  differs, the run is refused.
- The stored region locks cannot be read: refused, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `shape`, `harmonize` and `restyle` MUST use the shared lock check of MG-3558 before they write anything.
- **FR-002**: The codes `shape.lock_violation`, `harmonize.lock_violation` and `restyle.lock_violation` and the exit code 5 MUST stay; the text
  after the code MUST be the one of the shared check.
- **FR-003**: Every change that the three commands refuse today MUST still be refused with the same code, including the refusals
  that come first: `shape.locked`, `shape.locked_section`, `shape.already_shaped`, `restyle.locked`, `restyle.locked_section`.
- **FR-004**: Every change that is accepted today and does not alter how locked bars are heard MUST be accepted.
- **FR-005**: For songs without locks the output files and the text MUST be the same bytes as before.
- **FR-006**: The test that runs the writing commands on locked songs MUST run all three.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 options of `shape` are refused when they would be heard in region-locked bars, with 0 files written.
- **SC-002**: The same 3 options are accepted when they do not reach the locked bars or the locked track.
- **SC-003**: The earlier tests of the three commands pass unchanged.
- **SC-004**: Planted faults are caught: the old comparison put back in `shape`; a changed key and a changed controller in `harmonize` and
  `restyle`.

## Assumptions

- Command line only, so there is no classic and folder pair. The song workspace has the same rule since MG-3561.
- The pending MG-2272 asks for the same of the song workspace (its AC-2 and AC-4); nothing of it is built here.
