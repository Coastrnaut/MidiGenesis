# Feature Specification: The seam table shows the cadence of each section end

**Feature Branch**: `feat/g-checks-2`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3083 (review unit RR21-0005; the same request is AC-6 of CAP-0599): a section end without a cadence shows undefined at
its bar, and a PAC is shown as PAC. Known failure: the missing cadence is shown as "none".

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Does the existing cadence field change from "none" to "undefined"? → A: No. Recorded studies read it; the table gets a new field
  for the reader and keeps the old one.
- Q: Which bar is "its bar"? → A: The first bar of the next section, counted from 1, as in the other seam reports.
- Q: Do the two reasons for undefined get different words? → A: No. The old fields still tell them apart.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read how each section ends (Priority: P1)

A musician or researcher asks for the seam table of a plan. For every place where one section ends and the next begins, the table
says at which bar that is and which cadence closes the section. Where there is no cadence, it says "undefined" in plain words.

**Why this priority**: today the row has no bar, and a section end without a cadence reads either "none" or nothing at all, so the
reader cannot tell a missing cadence from missing data and has to count bars.

**Independent Test**: a plan with every note written out, whose first section ends with a perfect authentic cadence, the second with
two chords that make no cadence, and the third with silence.

**Acceptance Scenarios**:

1. **Given** a section that ends with a perfect authentic cadence, **When** the seam table is made, **Then** its row shows `PAC` and
   the bar where the next section starts.
2. **Given** a section that ends without a cadence, **When** the seam table is made, **Then** its row shows `undefined` and its bar.
3. **Given** a section whose last chord cannot be read, for example silence, **When** the table is made, **Then** its row shows
   `undefined` and its bar.

### Edge Cases

- The other cadence types (IAC, HC, PC, DC) are shown under their own names.
- A plan with one section has no rows.
- The end of the song is not a boundary between two sections and has no row.
- The numbers a study computes from the table (hits, share of undefined ends) stay as they are, also where "none" is counted as a
  readable ending without a cadence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every row MUST show the bar of the boundary: the first bar of the next section, counted from 1.
- **FR-002**: Every row MUST show the cadence that closes the section: PAC, IAC, HC, PC or DC, or the word `undefined`.
- **FR-003**: `undefined` MUST be shown both when the chords make no cadence and when no cadence can be read. "none" or an empty
  value MUST NOT be shown there.
- **FR-004**: The fields and numbers the table already has MUST keep their values.
- **FR-005**: The help and the reference of the command MUST name the two new fields.
- **FR-006**: The test MUST run the command itself on a plan with known cadences.

### Key Entities

- **Section end row**: the two sections, the bar, the cadence shown, and the values the table already had.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the written plan the three rows show PAC at bar 5, undefined at bar 9 and undefined at bar 13.
- **SC-002**: With the step that shows the cadence skipped, the test fails.
- **SC-003**: All recorded values of the earlier test cases of the table are unchanged.

## Assumptions

- "Its bar" is the first bar of the next section, as in the other seam reports of the product.
- The entry is the existing seam table command (MG-921). The studio window has its own boundary cadence panel and is out of scope.
- Offline and read-only; no provider is contacted.
- Depends on MG-921. No other feature is needed.
