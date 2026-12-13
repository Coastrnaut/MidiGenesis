# Feature Specification: One album, from the automatic run to the exported files

**Feature Branch**: `feat/b1000-album-checks`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2825: one fixture album shows the whole handoff on the command line: the automatic run stores an album, the duplicate check reads that
album and reports every pair of tracks, and the export writes that same album's files.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does the order of the two names in a pair matter? -> A: No. A pair counts in either order, but only one of the two orders may appear.
- Q: Must the verdicts of the pairs be "clear"? -> A: No. The test asks for a verdict on each pair; which verdict a pair gets is checked elsewhere.
- Q: Which of the repeated runs is exported twice? -> A: The first one, right after the check, so check and export read the same album revision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trust the duplicate check after an automatic run (Priority: P1)

A musician lets the program make a four-song album and then asks for the duplicate check without naming an album. The answer must be about the album
just made, and it must not leave out a pair.

**Why this priority**: a missing pair looks the same as a clean one, so a copy could go unseen.

**Independent Test**: run both commands on one project and compare the listed pairs with all pairs of the album's tracks.

**Acceptance Scenarios**:

1. **Given** the album of an automatic run with four tracks, **When** the duplicate check runs, **Then** it reads that stored album and lists all six pairs,
   each once, with a verdict.
2. **Given** that list, **When** it is compared with the album's tracks, **Then** no pair names a track twice and no pair appears in both orders.

### User Story 2 - Export what was checked (Priority: P1)

The musician exports the album and gets the files of the same songs that the check compared.

**Why this priority**: a check of one version and an export of another would make the check worthless.

**Independent Test**: compare the song versions named by the check and by the export, and the files on disk with the export's list.

**Acceptance Scenarios**:

1. **Given** the checked album, **When** it is exported to an empty folder, **Then** the folder holds one MIDI file and one plan file for each track and one
   description of the album, and nothing else but the export's own list.
2. **Given** the check and the export, **When** their track lists are compared, **Then** both name the same song version for every track.
3. **Given** a folder that already holds the export, **When** the album is exported there again without permission to replace files, **Then** it is refused and
   no file changes.

### Edge Cases

- The pair list could have the right length with one pair twice and another missing: each expected pair is looked up by its names.
- The export folder already holds one file of the same name: refused before any file is written.
- A second automatic run adds a new album revision: the existing checks of that case stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST run the automatic album, the duplicate check and the export one after the other on one project.
- **FR-002**: It MUST check that the duplicate check lists each pair of the album's tracks exactly once, in either order, each with a verdict.
- **FR-003**: It MUST check that the duplicate check and the export name the same album revision and, per track, the same song version.
- **FR-004**: It MUST check that the export writes one MIDI file and one plan file per track, that every listed file exists, and that no other file appears.
- **FR-005**: It MUST check that a second export into the same folder without permission to replace is refused and leaves every file as it was, and
  that an export into a folder holding just one file of the same name is refused before any other file appears.
- **FR-006**: The existing checks of the automatic album MUST stay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the four-track album, exactly the 6 possible pairs are found, 0 missing and 0 double.
- **SC-002**: For 4 of 4 tracks the checked and the exported version are equal.
- **SC-003**: After the refused second export, 100% of the files are unchanged.

## Assumptions

- The product already does all of this; the feature adds the missing proof. If the test finds a fault in the final test run, the fault is fixed there.
- The four-song development brief that the automatic album test already uses is the fixture.
- Counting the tracks and reading the stored revision are already checked by that test.
