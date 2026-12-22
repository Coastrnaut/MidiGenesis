# Feature Specification: Shared-field preview and kept conflict reasons (MG-2480)

**Feature Branch**: `feat/r7-g002-privacy`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2480 (R8-207), extends the passed MG-388 candidate promotion. Sources CX017-0005 and CX017-0013.

## Clarifications

### Session 2026-12-21

- Q: Which kinds of data are rows in the preview? → A: tempo, metre, key, title, note events, chords, sections, locks (constraints), the person's constraints, wider-context summaries of the song's sections and of the other tracks, and the withheld counts; each row only when the request carries it.
- Q: How is the summary-only request compared with the selected-bars one when they are different formats? → A: Each is previewed from its own content with the same row names; the comparison is by row name.
- Q: Should AC-2 change what a committed merge stores? → A: No; the test proves what is kept (report on refusal, decision lineage on commit). Keeping each answered conflict's reason in the stored decision is not in this feature's acceptance and is reported as an open point.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See exactly which kinds of song data a selected-bars action shares (Priority: P1)

Before a role works on selected bars, the consent preview lists the kinds of data the request carries: the song's
tempo, metre and key; the note events of the selected tracks in those bars; the chords and sections there; the locks as
constraints; the person's own constraints; the title only when the person shares it; and the counts of anything withheld
as private. The list is read from the request that would be sent, so it cannot drift from it.

**Why this priority**: AC-1; the person consents to what is shared, so the preview must name it exactly.

**Independent Test**: For one song and one brief, build the summary-only request and the selected-bars request, preview
both, and compare each preview with the request it came from; mark a region private with the title shared and check the
region's notes stay out.

**Acceptance Scenarios**:

1. **Given** a song with a selected track in bars 1-4, **When** the selected-bars request is previewed, **Then** each
   kind of data in the request appears once in the preview with its count, and nothing absent from the request appears.
2. **Given** the same brief, **When** the summary-only request is previewed, **Then** it lists no note events; the
   difference between the two previews is exactly what FR-005 names.
3. **Given** a private region over bars 1-2 of the selected track and the title shared song-wide, **When** the
   request is previewed, **Then** the title is listed, the region's notes are not in the request, and the preview shows
   only their count as withheld.
4. **Given** a planted fixed, hand-written list, **When** it is compared with the request, **Then** the test refuses it.

---

### User Story 2 - Conflict reasons stay with their source, base and decision (Priority: P2)

When a promotion or merge is refused because of conflicts, the report keeps every conflict's reason beside the source,
base and target versions and the candidate, and nothing is written. When a promotion is committed, its decision
lineage (the promote decision, the candidate as the second parent, the candidate's hash in the rationale) is kept and
reads back the same after reopening.

**Why this priority**: AC-2; a person reviewing a refusal later must see why, and what it came from.

**Independent Test**: Stage a conflicting promotion, apply it, and read the refusal report; then commit a clean
promotion, reopen the song and read its decision.

**Acceptance Scenarios**:

1. **Given** a candidate that conflicts with the target, **When** the promotion is applied, **Then** it is refused,
   the report lists each conflict with kind, identity and reason beside the incoming, ancestor and target revisions and
   the candidate's revision and hash, and the store is unchanged.
2. **Given** a clean candidate, **When** it is promoted and the song is reopened, **Then** the new version has the
   candidate as its second parent and a promote decision whose rationale names the candidate's hash.

### Edge Cases

- A private track selected for the action is withheld entirely; only the count shows.
- A wider-context opt-in adds summaries of the other tracks (counts and ranges), never their notes; the preview names
  them as summaries.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared-field preview MUST be derived from the request's own content, one row per kind of data, with
  its count, in a fixed order.
- **FR-002**: The preview MUST name nothing the request does not carry, and MUST name everything it carries.
- **FR-003**: Withheld private material MUST appear in the preview only as counts.
- **FR-004**: A song-wide sharing setting MUST NOT bring a private region's notes into the request.
- **FR-005**: The summary-only and selected-bars previews of the same brief MUST differ exactly in what the two requests
  carry: the selected-bars request adds the note events, locks, constraints and withheld counts and covers only the
  selection's chords and sections; the summary-only request carries every section and chord and a summary of every
  track, never note events.
- **FR-006**: A refused promotion or merge MUST report each conflict's kind, identity and reason beside the incoming,
  ancestor and target revisions (and the candidate for a promotion) and MUST write nothing.
- **FR-007**: A committed promotion MUST keep its decision lineage across reopening.
- **FR-008**: No provider and no network; existing goldens and the request bytes stay unchanged.

### Key Entities

- **Shared-field row**: kind of data, what it covers (tracks and bars), count.
- **Refusal report**: conflicts with reasons, source, base, target, candidate.

## Success Criteria *(mandatory)*

- **SC-001**: For 2 requests (summary-only, selected-bars), 100% of the kinds of data in the request are listed and 0 are
  listed that are not in it.
- **SC-002**: 0 notes of the private region are in the request with the title shared; the withheld count equals the
  region's notes.
- **SC-003**: The planted hand-written list fails (1 of 1).
- **SC-004**: 1 refused promotion reports every conflict with its reason and writes 0 records; 1 committed promotion keeps
  its lineage after reopening.

## Assumptions

- The summary-only request is the MG-179 musical summary; the selected-bars request is the MG-488 scoped context.
- Showing the rows inside the studio's payload inspector is a later step; this feature provides the rows and proves them.
