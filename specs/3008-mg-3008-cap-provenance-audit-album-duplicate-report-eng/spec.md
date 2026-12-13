# Feature Specification: The album duplicate alert names what it compared

**Feature Branch**: `feat/b1000-album-checks`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3008: the alert about near-duplicate songs in an album names the track revision, the exempted reuses and the threshold status. The test
accepts an alert that does, and rejects a planted one that does not.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where do the versions go, inside the comparison report or beside it? → A: Beside it. Recorded reports and their readers stay valid, and the
  comparison itself knows songs, not stored versions.
- Q: Are tracks listed when there are too few songs to compare? → A: Yes. The reader sees which tracks lack a song.
- Q: Does each flag repeat the versions? → A: No. A flag's pair names two track ids, and the list gives each id's version once.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know which versions an alert is about (Priority: P1)

A musician is told that two songs of an album are near copies. A day later one of them has been edited. The musician reads the stored alert and sees
which version of each song it was about, so an old alert isn't taken for a statement about the new version.

**Why this priority**: the album's own revision doesn't change when a song on one of its branches is edited, so today an alert can't be tied to the
notes it compared.

**Independent Test**: run the check, edit one song, run it again and compare the named versions.

**Acceptance Scenarios**:

1. **Given** an album of three songs, **When** the duplicate check runs, **Then** its result names each album track once, in album order, with the
   track's branch and the version that was compared.
2. **Given** that album after an edit of one song, **When** the check runs again, **Then** only that song's version differs between the two results.
3. **Given** an album track without a song yet, **When** the check runs, **Then** the track is listed without a branch and without a version.

### User Story 2 - See what was left out and how firm the limits are (Priority: P1)

The musician also sees which planned motif uses were left out of the comparison and that the limits behind a flag are provisional.

**Why this priority**: without these two facts a flag or a "clear" reads as firmer than it is.

**Independent Test**: check a complete alert, then remove each part in turn and check that the alert is judged incomplete.

**Acceptance Scenarios**:

1. **Given** an album with a declared motif that occurs in a song, **When** the check runs, **Then** each motif use left out is listed with its song,
   motif, track and bars.
2. **Given** a flagged pair, **When** the alert is read, **Then** every flag states the status of its limit.
3. **Given** an alert from which the track versions, one version, the list of exempted uses or a limit's status was removed, **When** the completeness check
   of the test reads it, **Then** it rejects the alert.

### Edge Cases

- Two album tracks name the same branch: both rows name that same version, and the pair is compared as usual.
- A track has no song: no version is invented; the row stays with empty values.
- A track names a branch that no longer exists: the check is refused with the track and branch named, as today; no partial alert is given.
- Fewer than two songs: the outcome stays "too few songs" and the rows are still listed.
- An older album revision is asked for: the rows name the versions the check read, which are the current ones of that revision's branches.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The result of the album duplicate check MUST list every track of the album it read, in album order, with the track's id, its branch and the song
  version that was compared.
- **FR-002**: A track without a song MUST be listed with an empty branch and an empty version.
- **FR-003**: The versions MUST be those of the same read that supplied the compared notes, not of a second read.
- **FR-004**: The comparison, its report, its limits, its version labels and its outcomes MUST stay as they are.
- **FR-005**: The result MUST keep listing each exempted motif use, and every flag MUST keep stating the status of its limit.
- **FR-006**: The published description of the command's result MUST name the new list.
- **FR-007**: A test MUST judge an alert complete only when FR-001, FR-002 and FR-005 hold, and MUST reject planted alerts that lack one of them.

### Key Entities

- **Compared track**: an album track with its branch and the song version the check read.
- **Exempted reuse**: a use of a motif that the album's plan declares; it is left out of the comparison and listed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every album track with a song, the alert names exactly one version, and it equals the head of the track's branch at that time.
- **SC-002**: After an edit of one of N songs, exactly one of the N named versions changes.
- **SC-003**: Each planted incomplete alert is rejected, and the unchanged one is accepted.
- **SC-004**: The comparison report of an unchanged album is equal before and after this change.

## Assumptions

- The exempted uses and the limit status are already in the report; this feature adds the versions and the check that all three are there.
- The list uses the same three names as the track list of the album export, so one reader can handle both.
- The limits stay provisional; calibrating them is other work.
