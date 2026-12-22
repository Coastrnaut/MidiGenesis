# Feature Specification: A diverse archive of candidates, each opening as a draft

**Feature Branch**: `feat/g-musician-tools`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2012 (CAP-0437, AC-1): "Choose diverse candidate archive: candidates pairwise below similarity threshold; each
opens as draft."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: What already exists? → A: Stored candidates (MG-363), each saved on its own draft branch, the candidate browser
  (MG-497) and the batch similarity measure (MG-687 fingerprints). Nothing chooses a set of candidates that are unlike each
  other.
- Q: Which similarity and which threshold? → A: The note-line fingerprint similarity used for near duplicates (0 = nothing
  shared, 1 = the same lines), with the same default threshold, 0.8: two candidates whose similarity is 0.8 or more are too
  alike.
- Q: In which order are candidates taken? → A: In the order given (the browser's order); the first is always kept, each
  later one is kept only when it is below the threshold against every kept one.
- Q: What does "opens as a draft" mean? → A: The kept candidate's own draft branch opens, and its content is the content the
  record names; nothing is written, and main is not touched.
- Q: Where does the list of candidates come from, and how long can it be? → A: Any list of stored candidate record
  hashes, usually one task's candidates in storage order; up to 100 candidates (SC-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep only candidates that differ (Priority: P1)

The system has made many candidates for one task; several are near copies. It builds an archive of candidates that are
pairwise unlike each other, so a person compares real alternatives.

**Independent Test**: six stored candidates, two pairs of near copies; the archive keeps four.

**Acceptance Scenarios**:

1. **Given** stored candidates with near copies, **When** the archive is chosen, **Then** every pair in it is below the
   threshold and each left-out candidate names the kept one it is too like.
2. **Given** a threshold of 1, **When** the archive is chosen, **Then** only exact copies are left out.
3. **Given** the same candidates and threshold, **When** the archive is chosen twice, **Then** the result is the same.

### User Story 2 - Each kept candidate opens as a draft (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the archive, **When** each entry is opened, **Then** it opens on its draft branch with the content its record
   names.
2. **Given** a candidate whose branch is main or whose content does not match its record, **When** the archive is chosen,
   **Then** it is not kept and the reason is given.
3. **Given** any archive, **When** it is chosen and opened, **Then** the workspace is unchanged.

### Edge Cases

- An empty list: an empty archive.
- A candidate without pitched notes has no fingerprint: it is kept only when no other kept candidate is also without one.
- A threshold outside 0..1 is refused.
- An unknown record: refused with its error, nothing chosen.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST choose, from a list of stored candidates, an archive whose members are pairwise below the
  similarity threshold (default 0.8).
- **FR-002**: Candidates MUST be taken in the given order; a candidate MUST be kept only when it is below the threshold
  against every kept member.
- **FR-003**: Each left-out candidate MUST name the reason: the kept member it is too like (with the similarity), not a draft,
  or content mismatch.
- **FR-004**: Each kept member MUST open on its own draft branch with its record's content hash.
- **FR-005**: Choosing and opening MUST write nothing.
- **FR-006**: The result MUST include the similarity of every kept pair.

### Key Entities

- **Diverse archive**: kept members (record hash, draft branch, revision), left-out candidates with reasons, pair
  similarities, threshold.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test set, every kept pair is below the threshold and every left-out candidate is at or above it against
  a kept one.
- **SC-002**: Every kept member opens as a draft whose content hash equals the record's.
- **SC-003**: A planted archive with the diversity step skipped fails the test.
- **SC-004**: An archive is chosen from 100 candidates in under one second.

## Assumptions

- Core only; no new window. The browser can show the archive later (not in this id).
- Offline; similarity is a measure of shared note lines, not a judgement.
