# Feature Specification: The 32-lane round trip

**Feature Branch**: `feat/mg-3580-3584-lane-identity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Lead brief group 1b, MG-3584: "The 32-lane round trip (tests written, not run): all 32 lanes through edit, lock, reopen and export, same IDs and names, empty lanes kept. SMF reading up to 256 tracks stays as is."

## What exists today

Read at integ/build-1000 1ca4de95a plus MG-3580..3583 on this branch.

- Each piece has its own test: lane references (MG-3580), empty lanes and 32-lane layouts (MG-3581), channel plans and per-port songs (MG-3582), lane locks (MG-3583).
- No single test takes one 32-lane song through every step in a row, so a step that quietly drops an ID, a name, an empty lane or a lock for the next step is not caught.
- The MIDI reader accepts up to 256 tracks (`ReadLimits.maxTracks`); nothing here changes it.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (build-1000 rules).

- Q: What song does the round trip use? → A: 32 lanes declared in one layout: lane 1 drums, lanes 2..32 melodic with different instruments, names repeating ("Horn" on lanes 31 and 32, "Guitar" on lanes 3 and 4), lanes 6 and 20 empty, each other lane one or two notes, lane 10 with a bend.
- Q: Which steps, in which order? → A: (1) declare, (2) edit lane 31 by ID, (3) lock lane 32 by ID and lane 2 by name, (4) save and reopen, (5) a refused edit of lane 32 and an accepted edit of lane 31 on the reopened song, (6) plan channels on 3 ports and make per-port songs, (7) write and read each port file, (8) import each with empty lanes kept.
- Q: What must hold after every step? → A: the same 32 IDs in the same order, the same names, lanes 6 and 20 present and empty, and exactly lanes 2 and 32 locked, wherever IDs and locks exist (MIDI files hold no IDs or locks; after step 8 names, order and emptiness are compared instead).
- Q: How many ports? → A: 31 melodic lanes with different instruments and one drum lane need 3 ports (15 + 15 + 1 melodic, drums on port 1), per MG-3582.
- Q: Is the test run? → A: Written and compiled only; it runs in the one full test run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One song, every step (Priority: P1)

**Why this priority**: the parity proof needs 27-lane chart songs to survive the whole path; 32 gives headroom.

**Independent Test**: the round-trip section of the lanes check.

**Acceptance Scenarios**:

1. **Given** the 32-lane song, **When** it is edited, locked, saved and reopened, **Then** IDs, names, empty lanes and locks are unchanged except for the edit.
2. **Given** the reopened song, **When** lane 32 is edited, **Then** the save is refused naming `'Horn' (id <n>)`; **When** lane 31 is edited, **Then** it may be saved.
3. **Given** the reopened song, **When** it is planned on 3 ports and written to 3 files, **Then** the port songs hold 16, 15 and 1 lanes, and reading and importing the 3 files with empty lanes kept gives back 32 lanes in song order with the same names, lanes 6 and 20 empty, and lane 10's bend.

### Edge Cases

- A plan with 2 ports is refused (needs 3), with no file written.
- The MIDI reader limit of 256 tracks is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The round-trip test MUST take one 32-lane song through declare, edit, lock, save, reopen, channel plan, per-port songs, MIDI write, MIDI read and import with empty lanes kept.
- **FR-002**: After every step that keeps IDs, the test MUST compare the 32 IDs, names, empty lanes and locks with the expected values.
- **FR-003**: After the MIDI steps the test MUST compare names, order (by concatenating the ports in order), empty lanes and lane 10's bend.
- **FR-004**: The MIDI read limit MUST stay 256 tracks.

### Key Entities

- **The 32-lane round-trip song**: as in Clarifications.

## Success Criteria *(mandatory)*

- **SC-001**: 32 of 32 lanes keep ID and name through every ID-keeping step; 2 of 2 empty lanes survive every step.
- **SC-002**: Exactly 2 lanes are locked after every step that keeps locks.
- **SC-003**: The import of the 3 port files gives 32 lanes.

## Assumptions

- Tests written and compiled, not run (build-1000).
- Lane 2's name ("Bass") is unique, so locking it by name is allowed; lane 32 shares its name and is locked only by `id:<n>` (clarify pass, no further open questions).
- No product code is expected; a defect found while writing the test is fixed in the feature it belongs to.
