# Feature Specification: Compose refusal on a locked song names the lock (MG-3700)

**Feature Branch**: `feat/mg-3700`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "`midigenesis_ws compose` on a song with a locked bar refuses with a message that misleads. The refusal should name the locked bar and the change compose would have made." Found by MG-3531 (W7-60).

Today, composing into a song whose harmony has a locked bar (the workbench fixture: `HARMONY { C | Am | F | G; LOCK BAR 2 }`) stops with `ws.service.not_permitted` "only the person can lock or unlock material". The person did not ask compose to change a lock. Compose writes a whole new song, and that new song would replace the locked material. The message names neither.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Does compose refuse when the song has a lock the new song would happen to leave unchanged? → A: Yes; compose would still drop the lock itself, so any lock refuses (FR-001); the message then says compose would remove that lock.
- Q: Where is the check made: in the command line only, or in the shared full-song workflow? → A: In the shared workflow, before its first write, so the command line and the MCP song tool give the same refusal.
- Q: Which exit code does the command line use? → A: 7 (refused), as today and as for every other lock refusal; only the code and message change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The refusal says what is locked and what compose would change (Priority: P1)

A person runs compose on a song in which they locked a bar. Compose refuses and the message names the locked material in plain words (for a locked chord: its bar and chord, and the chord the new song would put there), says how many more locked items the new song would change, says that nothing was written, and says what the person can do (unlock it in the studio, or compose into a new song folder).

**Why this priority**: the fix itself; the old message sends the person looking for a lock change they never asked for.

**Independent Test**: import the workbench fixture (locked bar 2), run compose: exit 7, code `ws.service.locked`, the message names bar 2 and its chord Am and the new song's chord there; the song's history and branches are the same before and after.

**Acceptance Scenarios**:

1. **Given** a song whose chord in bar 2 is locked, **When** compose runs, **Then** it refuses with code `ws.service.locked`, exit 7, and a message naming "bar 2", the locked chord and the chord the new song would put there.
2. **Given** the same refusal, **When** the song is read afterwards, **Then** its versions, branches and drafts are as before (nothing written).
3. **Given** the same request with `--json`, **When** it refuses, **Then** the error object carries the same code and message.

---

### User Story 2 - Songs without locks compose exactly as before (Priority: P1)

**Why this priority**: the check must not change any song it does not concern.

**Independent Test**: the existing compose tests and their pinned results pass unchanged.

**Acceptance Scenarios**:

1. **Given** a song without any lock, **When** compose runs, **Then** the result is byte-identical to before this change (same drafts, same hashes).

---

### User Story 3 - The old message cannot come back unnoticed (Priority: P2)

**Independent Test**: the test's message check run on a planted copy of the old message fails.

**Acceptance Scenarios**:

1. **Given** the text "only the person can lock or unlock material", **When** the test's check of the refusal message reads it, **Then** the check fails (it names no bar and no change).

### Edge Cases

- Several locked items: the message names the first in a fixed order (tracks, notes, chords, sections, region locks, as the lock rule lists them) and the count of the rest.
- A lock the new song would leave unchanged: compose still refuses (it would drop the lock itself); the message names that lock and says compose would remove it.
- A locked track, note, section or region lock: named by track name, note place (track and bar), section label and bars, or region lock id.
- The new song has no chord at a locked chord's bar: the message says the chord would be removed.
- The MCP song tool uses the same workflow and gets the same refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before writing anything, the full-song workflow MUST check the song's locked material; when the song has any lock, it MUST refuse with code `ws.service.locked` and write nothing (no draft, no branch, no version).
- **FR-002**: The message MUST name the first locked item the new song would change, in plain words: for a chord its bar (1-based) and chord symbol and the new song's chord at that bar (or that it would be removed); for a track its name; for a note its track and bar; for a section its label and bars; for a region lock its id.
- **FR-003**: The message MUST say how many more locked items would change (when any), that nothing was written, and the way on: unlock it in the studio, or compose into a new song folder.
- **FR-004**: The message MUST NOT say "only the person can lock or unlock material" for this case.
- **FR-005**: A song without locks MUST compose exactly as before (byte-identical results).
- **FR-006**: The command line keeps its exit code for this refusal (7) and prints the code and message in text and JSON as for any refusal.
- **FR-007**: No override is added; the lock rules of the workspace are unchanged.

### Key Entities

- **Lock refusal**: code, message (first changed lock, count of the rest, "nothing was written", the way on).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the workbench fixture, compose refuses with exit 7, the message contains "bar 2" and "Am", and the song's history listing (every branch, every version) is identical before and after.
- **SC-002**: Every existing compose test passes unchanged (no pinned hash changes).
- **SC-003**: The planted old message fails the test's message check.

## Assumptions

- "Locked bar" covers every kind of lock the song can hold; the chord lock of the fixture is the reported case.
- The new song is the one compose would write (same request, same seed); describing its chord at the locked bar is offline and deterministic.
