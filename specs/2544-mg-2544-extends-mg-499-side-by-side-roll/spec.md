# Feature Specification: MG-2544 Find a passage version by section (extends MG-499)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-499 side-by-side roll (source R8-271, unit CX014-0192). AC-1: retrieve a passage version by section, at the variation palette (test backlog.r8_271.ac01).

## What already exists on main

- Several versions of chosen bars of one part can be made and stored (MG-1663, `studio part alternatives`). Each version is stored as its own draft line of the song with one candidate version, never applied to the song until the person approves it.
- The side-by-side roll (MG-499) shows the base and one stored candidate in two read-only rolls with shared scroll, zoom and selection, and promotes only after an explicit confirmation.
- There is no way, in the studio, to find the stored versions that belong to a section: the person must already know the candidate's record.

## Smallest testable reading

"Variation palette" is read as a list in the side-by-side roll panel: the person picks a section of the song (by its label), the list shows the stored passage versions whose changes lie inside that section's bars, and choosing one shows it beside the base. "Retrieve" means open for comparison; it never changes the song (approval stays MG-499's explicit promotion).

## Clarifications

### Session 2026-12-22

- Q: Which stored versions are candidates for the list? → A: Every stored candidate version an agent wrote on a draft line of the song (whatever made it: passage versions, other proposals); the person's own drafts are not stored versions; the section rule (FR-002) decides. Rows use the reason stored with the version, which for passage versions is "<part> bars <a>-<b>, seed <n>".
- Q: In what order are rows listed? → A: The order the versions were stored (oldest first).
- Q: Should this id be split? → A: No; about 3 h. If it runs long, the listing rule and its test (no window) are one part and the panel list the other; the lead may split along that line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the versions of the chorus (Priority: P1)

A musician made three versions of the chorus bass (bars 9-12) and two of the verse lead (bars 1-4). In the side-by-side panel they choose the section "chorus" and see the three chorus versions, each named by part, bars and seed. Choosing one shows it beside the base with synced scroll, zoom and selection.

**Why this priority**: The only ask of this id.

**Independent Test**: In a song workspace with stored versions for two sections, choosing a section lists exactly the versions whose changed notes lie inside that section's bars; choosing a row shows that version; the song and its head are unchanged.

**Acceptance Scenarios**:

1. **Given** versions stored for "chorus" (3) and "verse" (2), **When** "chorus" is chosen, **Then** 3 rows are listed, named "<part> bars <a>-<b>, seed <n>", in the order they were stored (Clarifications Q2).
2. **Given** that list, **When** a row is opened (double-click, or Up/Down and Return), **Then** the candidate roll shows that version beside the base, and the panel's status names it.
3. **Given** a version whose changes reach past the section's last bar, **When** that section is chosen, **Then** it is not listed (it belongs to no single section).
4. **Given** a section with no stored versions, **When** it is chosen, **Then** the list says "No stored versions for this section." and the candidate roll stays as it was.
5. **Given** a version stored on an older head than the current one, **When** it is listed, **Then** its row says it was made on an older version of the song (the base roll shows the version it was made on, as MG-499 already does).
6. **Given** MG-499 as passed (no section list), **When** the test runs, **Then** it fails.

### Edge Cases

- A version that changes nothing (no note differs): not listed.
- A section that was renamed or moved after the versions were made: the list uses the bars of the section in the version's own base song.
- Archived or deleted version lines: not listed.
- A classic `.mgproj` song (no song workspace): unchanged. The side-by-side panel is only built from a song folder's services (the Compare dock), so a classic song has no panel and no list, as today.
- A draft line with no fork point recorded: not listed.
- Nothing is edited: listing and showing read only. Promotion of a listed version follows FR-007.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The side-by-side roll panel MUST offer a choice of the sections of the song's current version (by label, in song order) and a list of stored passage versions for the chosen section.
- **FR-002**: A stored version (written by an agent on a draft line, not archived, with a known fork point) MUST be listed for a section only when every note it adds, removes or changes starts inside that section's bars in the version's own base song (from the section's first bar up to, not including, the bar after its last; for a changed note both the old and the new start), and it changes at least one note.
- **FR-003**: Each row MUST show the reason stored with the version (for passage versions: the part, the bars as people number them, first bar 1, and the seed; Clarifications Q1), and say when the version was made on an older version of the song (the line it was forked from has a newer version than its fork point).
- **FR-004**: Choosing a row by pointer or keyboard MUST show that version in the candidate roll beside its base, with MG-499's sync and read-only rules.
- **FR-005**: Listing and showing MUST not change the song, its head, any branch or any stored version.
- **FR-006**: The test MUST fail on each planted fault: MG-499 as passed (no list; FR-001), a listing that ignores the section's bars (FR-002), a listing that keeps versions that change nothing (FR-002), no older-version note (FR-003), the current version used as base instead of the fork point (FR-004), and showing that archives or moves a draft line (FR-005).
- **FR-007**: For a version shown from the list, the panel's Promote control MUST stay off and the status MUST say the version is approved from the proposals list; approval stays the existing explicit review.
- **FR-008**: The section choice and the list MUST have accessible names ("Section", "Stored versions of this section"), and rows MUST be reachable and opened with the keyboard (arrow keys move, Return opens) as well as by pointer (double-click opens).

## Success Criteria *(mandatory)*

- **SC-001**: For the fixture (3 chorus, 2 verse, 1 crossing both, 1 empty), choosing "chorus" lists 3, "verse" lists 2, and the crossing and empty versions are never listed.
- **SC-002**: The song, its head, every branch and every stored version are byte for byte the same after listing and showing.
- **SC-003**: Each planted fault fails the test.

## Assumptions

- Stored songs replay unchanged: no stored format changes, and a draft line missing a field (fork point) takes no new route (it is simply not listed).
- No provider is involved; the fixture versions are made offline with fixed seeds. No metric registry rows; nothing the CHART reads.
- GUI parts belong to the studio window slot. About 3 h; split line in Clarifications Q3.
