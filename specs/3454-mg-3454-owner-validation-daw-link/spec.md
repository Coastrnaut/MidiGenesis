# Feature Specification: Owner validation guide points to the moved DAW page

**Feature Branch**: `chore/lane-d-cleanup`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3454: docs/lab/owner/owner-validation.md line 111 names the DAW compatibility page where it lives now; no other line of the file changes (research cleanup lane D, LD-03)."

## Clarifications

### Session 2026-12-12

Answered by the agent with documented, reversible defaults.

- Q: Does the change need a new recorded digest in the ledger, where MG-299 and MG-351 cite this guide? → A: No. Their recorded digest is the one of the day they passed and has differed from the file since the edits of 2026-12-04 and 2026-12-05; no check compares it. The ledger is not edited here; the fact is reported to the lead.
- Q: Are the neighbouring lines re-wrapped? → A: No, one line changes only (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner follows the DAW import steps (Priority: P1)

The owner reads the validation guide, reaches the DAW import section and opens the page that holds the steps.

**Why this priority**: the page it names today does not exist, so the steps cannot be found from the guide.

**Independent Test**: open the path named in the "DAW import runners" section.

**Acceptance Scenarios**:

1. **Given** the guide on the changed revision, **When** the owner opens the page named for the DAW steps, **Then** the
   page exists and describes the two DAW import runs.
2. **Given** the old and new guide, **When** they are compared, **Then** exactly one line differs.


### Edge Cases

- The guide names the page a second time elsewhere: none today; a search for the old path in the file must find 0 hits.
- The new text makes the line longer than its neighbours: allowed, because re-wrapping would change other lines.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The DAW import section of `docs/lab/owner/owner-validation.md` MUST name `docs/lab/reference/guides/daw-compatibility.md`.
- **FR-002**: No other line of that file MUST change.
- **FR-003**: The named page MUST be a tracked file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 paths in the guide's DAW section point to a missing page (1 before).
- **SC-002**: The change is 1 line removed and 1 line added in 1 guide file.

## Assumptions

- The page keeps its current home until a later documentation move, which then updates this line with its other readers.
- The comment in the owner walkthrough check that says the guide is "pinned by a recorded digest and never edited" describes that check's own feature: no live check records a digest of the guide (searched 2026-12-12; the only hit is a dated inventory).
