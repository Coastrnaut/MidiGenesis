# Feature Specification: Roll edits in a classic song are refused inside a region lock, with the lock named

**Feature Branch**: `feat/r7-g115-studio-window` (no new branch)
**Created**: 2026-12-22
**Status**: Draft
**Ledger id**: MG-3928 (predecessors MG-443 region locks, MG-1559 time and edit locks, MG-413 layered roll edits)
**Input**: In a classic song (a .mgproj, no song folder) every layered-roll edit inside a region lock reached the song shown
and the saved .mgproj (24 of 24 classic cases). Song folders already refuse them. The roll's shared edit step must refuse any
roll edit that would change material a region lock protects, name the lock, and leave the song unchanged.

## Clarifications

### Session 2026-12-22

- Q: What does the refusal say, and with which code? → A: Code pianoroll.region_locked; text "the edit would change
  locked material: <locks>; nothing was changed", where <locks> is MG-443's lock description (for example "region:rl1
  (time lock; reason: groove approved)"). The studio shows it as the roll's refusal; the command line's studio edit maps it
  to its existing locked-material code ws.service.locked.
- Q: How is the planted variant made without changing the product? → A: On the roll's edit step itself, so that a later
  document-level lock check cannot hide it (amended 2026-12-22 at the MG-3931 agent's request): the edits the roll submits
  for the should-be-refused cases are replayed on the edit step, which must refuse each with pianoroll.region_locked naming
  the lock and leave the song unchanged; planted, the same edits applied with the region locks taken out of the song (the
  check removed) must break the lock for at least one edit. No product switch or environment variable is added.
- Q: How are the checks registered? → A: backlog.mg_3928.ac01 (classic matrix), backlog.mg_3928.ac02 (song-folder matrix)
  and backlog.mg_3928.ac03_planted, plus the glob test test_roll_region_lock; offscreen, with a timeout.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A region lock holds on the roll in a classic song (Priority: P1)

The person opens a classic song (.mgproj), adds a region lock over bar 1 of one track in the Region locks panel, and then
edits a protected note on the piano roll, by keyboard or mouse. An edit the lock forbids is refused: the song shown does
not change, the saved file does not change, and the refusal says which lock stopped it and why it was set.

**Why this priority**: locks are a hard rule of the studio; a lock that holds only in song folders lets approved material
be changed without warning.

**Independent Test**: In a classic song with a region lock added through the Region locks panel, make each of the eight roll
edits on a protected note, save as .mgproj, read the file back and compare the protected bar.

**Acceptance Scenarios**:

1. **Given** a classic song with a lock that protects everything in bar 1 of track A, **When** the person presses Up, Right,
   Alt+Shift+Right, = or Delete on a selected protected note, drags it, drags its start edge, or clicks with the draw tool
   inside the bar, **Then** every edit is refused, the refusal names the lock id and its reason, and the song shown and the
   saved .mgproj keep bar 1 exactly as before.
2. **Given** a time lock (start and length protected), **When** the same eight edits are made, **Then** move, resize, delete
   and add are refused with the lock named as a time lock, and pitch and velocity changes go through and are saved.
3. **Given** an edit lock (pitch and velocity protected), **When** the same eight edits are made, **Then** pitch, velocity,
   delete and add are refused with the lock named as an edit lock, and move and resize go through and are saved.

---

### User Story 2 - Song folders keep their behaviour (Priority: P1)

The same matrix in a song folder gives the same outcome: refused edits leave the head version unchanged, allowed edits are
stored.

**Why this priority**: the fix must not loosen or change the workspace's existing enforcement.

**Independent Test**: The same matrix in a song folder, reading the head version after the pending edit is stored.

**Acceptance Scenarios**:

1. **Given** a song folder with each of the three locks, **When** the eight edits are made, **Then** the refused and allowed
   edits are the same as in User Story 1, and the head version keeps bar 1 for every refused edit.

---

### User Story 3 - The check is shown to matter (Priority: P2)

The edits the roll submits are replayed on the roll's edit step itself, which refuses each protected one with the lock
named; a planted variant without the region-lock check lets them break the lock.

**Why this priority**: proves the test would catch the bug coming back.

**Independent Test**: Replay the submitted edits on the edit step with and without the check; expect refusals with the lock
named, and broken locks without the check.

**Acceptance Scenarios**:

1. **Given** the edits the roll submitted for the should-be-refused classic cases, **When** each is replayed on the edit
   step, **Then** it is refused with pianoroll.region_locked naming the lock and the song is unchanged; **When** it is
   replayed without the region-lock check (planted), **Then** at least one breaks the lock.

### Edge Cases

- An edit that touches protected and unprotected notes at once is refused as a whole; nothing is changed.
- An edit wholly outside every region lock is unaffected.
- A note that starts before the locked bar but sounds into it is protected (MG-443's sounding interval).
- A lock stored in a form that cannot be read refuses any edit of the song (MG-443 fail closed, "region:malformed").
- Track and note locks keep their existing refusals (the roll does not select such notes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll's shared edit step (used by the studio's layered roll in classic songs and song folders, and by the
  command line's studio edit) MUST refuse a note edit whose result changes material a region lock of the song protects,
  using MG-443's region-lock rule and MG-1559's time and edit aspects.
- **FR-002**: The refusal (code pianoroll.region_locked) MUST name each lock it breaks with its id, its kind (time lock or
  edit lock, none for a lock that protects everything) and its reason, and say that nothing was changed.
- **FR-003**: A refused edit MUST leave the song unchanged (no undo step, nothing saved).
- **FR-004**: Edits the locks allow, and edits outside every lock, MUST behave exactly as before.
- **FR-005**: In song folders the outcome of every case MUST stay the same as before (refused there already); the command
  line's studio edit reports the refusal with its existing locked-material error code.
- **FR-006**: The protected edits replayed on the edit step MUST be refused with the lock named; a planted variant without
  the check MUST break the lock for at least one of them.
- **FR-007**: No menu item, keyboard shortcut, file format or stored project changes; stored projects replay unchanged.

### Key Entities

- **Region lock**: a protected tick range on some or all tracks with a kind (everything, time, edit) and a reason (MG-443,
  MG-1559).
- **Roll edit**: one move, resize, pitch, velocity, delete or add made on the layered roll.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 24 of 24 classic cases (3 locks x 8 edits) give the expected outcome: 18 refused (8 + 6 + 4) with the lock
  named and the saved file unchanged, 6 allowed (0 + 2 + 4) and saved, as contracts/refusal.md (corrected at converge
  before any gate; it said 16 and 8).
- **SC-002**: 24 of 24 song-folder cases give the same outcomes.
- **SC-003**: The planted variant fails 1 of 1.
- **SC-004**: The existing roll, region-lock and command-line studio-edit tests pass unchanged.

## Assumptions

- The roll's edit step is the one place every roll edit passes through, in both storage modes (shown by the probe).
- Other studio edit paths that reach the document without the roll (chords, sections, automation, transforms, generated
  parts, whole-song replace) are probed separately and, if open, handled under a separate ledger id.
- Undo and redo go back to a state the person already had and are not refused (as in the workspace).
