# Feature Specification: Album stage planted cases

**Feature Branch**: `feat/g-album-stage`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3824, split from MG-1161 (album stage contract). "RP-220's 14 planted cases (a pass and a fail case for each of A1-A6
and H1) as versioned synthetic fixture albums."

## Clarifications

### Session 2026-12-21 (autonomous, reversible defaults)

- Q: One full copy of all songs per case, or shared songs? → A: Shared songs. A case names its album and its songs, and every file has
  its sha256 in the index. MG-1161's text asked for one folder per case; the same content is in fewer files, and a reader sees at once
  what a fail case changes.
- Q: When may a file of the set change? → A: Only together with its sha256 and a new index version. The check holds the sha256 of the
  index for each version, so a changed index under an old version is refused too.
- Q: Is the checker part of the program? → A: No. It is the test's own simple checker; RP-220's study brings its own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check a measure before it is used (Priority: P1)

A researcher wants to say "constraint X held in k of n songs" about an album. A measure may be used only when it says `holds` for an
album where X is known to hold and `violated` for an album where X is known to be broken. The researcher takes both albums from a
fixed set and gets the known answer with each.

**Why this priority**: RP-220 marks every measure as invalid until its two cases exist and give the right answers.

**Independent Test**: build the record of every case, apply the measure's rule to the record alone and compare with the known label.

**Acceptance Scenarios**:

1. **Given** the 14 cases, **When** each record is judged by its measure, **Then** every label equals the known one.
2. **Given** a fail case, **When** it is judged, **Then** the judgement names the song, the join or the pair where it fails.
3. **Given** the set with one known label swapped, **When** it is checked, **Then** the check fails and names that case.

---

### User Story 2 - Notice a changed or missing case (Priority: P2)

The set is evidence. A file that was changed, a case that was dropped or a case that could not be made must be visible.

**Why this priority**: a silently changed case would make later results wrong without a sign.

**Independent Test**: change one byte of a case file, or leave one case out, and run the check.

**Acceptance Scenarios**:

1. **Given** a file whose content differs from its recorded sha256, **When** the set is checked, **Then** it is refused and the file is
   named.
2. **Given** a set that lacks one of the 14 cases, **When** it is checked, **Then** it is refused unless the case is listed as not
   expressible with a reason.

### Edge Cases

- A song in the wrong place also has another tempo and key than planned. Only the measure of the case is judged.
- A constraint that the album does not declare is `not_applicable`, never `holds`. For A4, tempo band and key relation count separately: the declared part
  is judged, and only a join plan without both is `not_applicable`.
- A song without a version is `not_run`, never `holds`.
- The shared motif is no hook, so sharing it does not count as a copied hook.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The set MUST hold the 14 cases of RP-220 section 3 under their names, each with its measure, the planted property in
  words, the album, the songs, the known label and, for a fail case, the known place.
- **FR-002**: Every file of the set MUST have its sha256 in the set's index. The index MUST have a version, and an index whose
  content changed under the same version MUST be refused.
- **FR-003**: The check MUST refuse a changed file, a missing or doubled case, a wrong label and a case listed as not expressible
  without a reason, and name what is wrong.
- **FR-004**: The judgement MUST use the album-stage record alone, by the rules of the table below.
- **FR-005**: Labels MUST be `holds`, `violated`, `not_applicable` or `not_run`.
- **FR-006**: The songs and the album MUST be synthetic text made for this set. No real artist, song or album name, no audio and no
  holdout material.

| Measure | Rule on the record |
|---|---|
| A1 | every song has the title that the album declares for its place |
| A2 | the start tempo of every song is the declared tempo, within 0.01 beats per minute |
| A3 | the first key of every song is the declared key |
| A4 | at every join, the end and start tempo lie in the album's tempo band and the declared key relation holds |
| A5 | every motif of the album is found in every song |
| A6 | every program of a song is in the album's palette |
| H1 | no two songs share a hook fingerprint |

### Key Entities

- **Case**: name, measure, planted property, album, songs in realised order, known label and place.
- **Index**: version, cases, cases that cannot be expressed with their reasons, sha256 of every file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 14 of 14 cases are in the set or listed with a reason.
- **SC-002**: 100% of the cases give their known label and place.
- **SC-003**: For each case, swapping its known label makes the check fail and name it.
- **SC-004**: A changed file, a dropped case and a missing reason are each noticed.

## Assumptions

- `mg.album/1` has no field that assigns a motif to a song. In this set every motif of the album is assigned to every song.
- RP-220 also wants a planted case for the key relation alone. Its deviation note has not been issued, so that case is not in the set;
  a violated key relation is tested in MG-3823.
- H1 here means equal fingerprints. The comparison at a threshold belongs to E32.
- Depends on MG-1161 and MG-3823 (titles, hook fingerprints, key results in the record).
