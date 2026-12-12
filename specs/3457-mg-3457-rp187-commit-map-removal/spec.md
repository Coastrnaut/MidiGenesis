# Feature Specification: Delete the RP-187 commit map

**Feature Branch**: `chore/lane-d-cleanup`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3457: the RP-187 commit map is absent from main after a search shows nothing reads it; any reference is a plain name marked (git history) (research cleanup lane D, LD-07)."

## Clarifications

### Session 2026-12-12

Answered by the agent with documented, reversible defaults.

- Q: What counts as the map? → A: A file that pairs old and new commit ids of the 2026-12-05 history change.
- Q: What if a copy exists outside the repository? → A: It is outside main and outside this feature; the report names the question for the lead.
- Q: Is the RP-187 findings table the map? → A: No. It is a review table, already off main by owner decision of 2026-12-12.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No leftover map, no reader that needs it (Priority: P1)

A maintainer wants to be sure that the old-to-new commit table used on 2026-12-05 is not kept in the repository and that
no tool, test or page needs it.

**Why this priority**: a leftover table of retired commit ids is dead weight, and a hidden reader would break without it.

**Independent Test**: repeat the four searches recorded in the evidence file.

**Acceptance Scenarios**:

1. **Given** the tracked files, **When** they are searched for a map file or for lines pairing two commit ids, **Then**
   there are 0 hits.
2. **Given** the code, tests, build files and scripts, **When** they are searched for a reader of the map, **Then** there
   are 0 hits.
3. **Given** the pages that mention the map, **When** they are read, **Then** each mentions it in words as a past or
   deleted thing and none links to a file.


### Edge Cases

- The map was never committed: then there is nothing to delete on main, and the feature records that proof instead of a deletion.
- Another map has a similar name (the feature-id map `id-map.json`): it is a different, live file and stays.
- A copy outside the repository: not part of main; it is reported to the lead, not touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence MUST show the exact searches, their scope and their hit counts for: map files by name in tracked files and in main's history, lines pairing two commit ids, readers in code, and mentions in pages.
- **FR-002**: If a tracked map exists it MUST be deleted; if none exists the evidence MUST say so.
- **FR-003**: A mention that names a map file MUST become a plain name marked "(git history)"; mentions in words that name no file, dated records and gated specs stay.
- **FR-004**: The engineering feature-id map MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 tracked commit-map files and 0 readers on the final revision.
- **SC-002**: 0 mentions point to a map file.

## Assumptions

- "RP-187 commit map" means the old-to-new commit table of the 2026-12-05 history change, as defined in lane D's commit-ids record.
- The RP-187 findings table (a review result, not a commit map) left main earlier by owner decision and is not part of this feature.
