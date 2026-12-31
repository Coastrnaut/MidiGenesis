# Feature Specification: The studio says after opening which version it opened and what is not in it (MG-5377)

**Feature Branch**: `feat/night-group-2-ways` (specification only)

**Created**: 2026-12-31

**Status**: Draft. The code waits for MG-4667, which changes the same lines first.

**Input**: User description: "MG-5377: the way in for MG-3054. After a crash the studio says which version of which branch it opened or
recovered, when that was saved, that it equals the last saved version, what isn't in it and what was kept beside the song."

**Builds on**: MG-3054 (the report, a library part; recorded together with this, ruling 581), MG-346 (the question Recover song), MG-4667.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know what I have after a crash (Priority: P1)

The studio stopped while the musician worked. They open the song again. In the place where today only "Previous session: ..." stands,
they read which version they have, from when it is, and that later changes that were not saved are not in it.

**Why this priority**: Without it the person has to guess whether the last minutes are there.

**Independent Test**: A studio process is killed after a stored version; the song is opened in the real window, once with
Recover and once read-only, and the shown text is compared with one written by hand from the stored version.

**Acceptance Scenarios**:

1. **Given** a session that ended without closing, **When** the person chooses Recover, **Then** the window says Recovered with version number, branch and save time in local time, and that changes made after it and not saved are not in it.
2. **Given** the same session, **When** the song is opened without Recover, **Then** the first word is Opened.
3. **Given** drafts, interrupted tasks or proposals beside the song, **When** the text is shown, **Then** they are named with their number, also a draft that can't be read.

---

### User Story 2 - No false reassurance (Priority: P1)

**Why this priority**: "It equals the last saved version" is only worth saying when it was checked.

**Independent Test**: A song whose opened content is made to differ from the stored version, and a read-only opening while another program stores a version.

**Acceptance Scenarios**:

1. **Given** that the opened music differs from the stored version, **When** the text is shown, **Then** it says that, and never that the two are equal.
2. **Given** a read-only opening after which another program stored a newer version, **When** the text is shown, **Then** it names the newer version and doesn't call it damage.
3. **Given** that the report can't be made, **When** the song opens, **Then** today's first sentence stands there with the reason, and the song opens all the same.

### Edge Cases

- A clean opening that shows no summary today shows none.
- The song was opened on another branch than main: that branch is named.
- The person's edits that were kept beside the song (MG-4370) are named, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The text of the MG-3054 report MUST take the place of the first sentence of the recovery summary; the other sentences stay (AC-1).
- **FR-002**: The save time MUST be local time in the form of the computer's settings (AC-1).
- **FR-003**: Recovered MUST be said only when the person chose Recover (AC-1).
- **FR-004**: The result of the check MUST reach the person as it is: equal, different, or a newer version of another program (AC-2, AC-3).
- **FR-005**: Drafts that were kept or can't be read MUST be named with their number (AC-4).
- **FR-006**: A clean opening without a summary today MUST show none. Showing the text MUST store nothing, and assistive technology MUST be able to read it (AC-5).
- **FR-007**: The window MUST have no second wording: the text comes from the report.

## Success Criteria *(mandatory)*

- **SC-001**: In 3 of 3 cases (Recover, plain opening, read-only) the shown text is the text written by hand.
- **SC-002**: In 1 of 1 case with different content, "equals" doesn't occur in the shown text.
- **SC-003**: The song's stored records are the same before and after the text is shown.
- **SC-004**: Planted faults: today's first sentence; the result of the check not passed on. Each turns a named test red.

## Assumptions

- The report's own text gives the time in UTC for programs. It gets the time in words from the window; the sentence stays the report's.
- MG-4667 changes what happens when the check of the last session fails. This feature speaks only when that check succeeded.

## Clarifications

### Session 2026-12-31

- Q: Why is the code not written yet? → A: The ledger row says that MG-4667 comes first, because both change `recoverySummary` and the lines around the check in document.cpp. MG-4667 has no specification and no branch yet.
