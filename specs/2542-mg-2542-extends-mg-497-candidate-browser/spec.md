# Feature Specification: Filter the candidate browser by tag (MG-2542)

**Feature Branch**: `feat/g-studio-window-4`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2542, an addition to MG-497 (candidate browser) using the tags of MG-503 (candidate annotations). Test
`backlog.r8_269.ac01` [fail: the browser has no tag filter].

## Clarifications

### Session 2026-12-20

- Q: Is the tag also a column of the table? → A: no; the tags are in the row's spoken and tooltip text, so the nine columns stay.
- Q: What happens to a chosen tag that disappears on refresh? → A: the filter falls back to "Any", as the other filters do.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Show only the candidates I tagged (Priority: P1)

A musician has tagged some stored candidates ("keep", "dark"). In the candidate browser they choose a tag and see only
the candidates that carry it.

**Why this priority**: tags can be saved today but not used to find anything in the browser.

**Independent Test**: store two candidates, tag one, choose the tag, and count the rows.

**Acceptance Scenarios**:

1. **Given** stored candidates with different tags, **When** the person chooses a tag, **Then** only candidates with that
   tag are listed, in the same order as before.
2. **Given** a tag and another filter (for example status), **When** both are chosen, **Then** only candidates matching
   both are listed.
3. **Given** a candidate's tag was removed, **When** the browser is refreshed, **Then** that candidate is no longer
   listed under the tag, and a tag nobody uses is no longer offered.

### Edge Cases

- No candidate has a tag: the filter offers only "Any".
- A candidate with several tags is found under each of them.
- A candidate's notes cannot be read: the candidate is listed without tags and a note says why.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The candidate browser MUST offer a "Tag" filter whose choices are exactly the tags of the stored
  candidates' latest notes, sorted, plus "Any".
- **FR-002**: Choosing a tag MUST list only candidates that carry it, combined with every other chosen filter.
- **FR-003**: Each candidate's description MUST name its tags.
- **FR-004**: The filter MUST be reachable by keyboard and have a spoken name.
- **FR-005**: Listing and filtering MUST NOT store anything or contact a provider.
- **FR-006**: Unreadable notes of one candidate MUST NOT hide any candidate; a note MUST say what could not be read.

### Key Entities

- **Tag**: a short lower-case word the person saved with a candidate; up to 16 per candidate.

## Success Criteria *(mandatory)*

- **SC-001**: For every offered tag, the list holds 100% of the candidates with the tag and none without.
- **SC-002**: The song's stored records are the same before and after filtering.

## Assumptions

- Tags are written in the compare window's notes, unchanged by this feature. The browser reads them on open and Refresh.
