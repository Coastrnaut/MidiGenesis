# Feature Specification: Offer to prepare a stale edit again on the current song

**Feature Branch**: `feat/b1000-workspace-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1633 (ledger AC-4): "No automatic apply. A stale direct edit is still refused (ws.service.stale). The refusal
may offer a prepared re-application onto the head as a staged proposal, or a new alternative branch, with a report; it lands
only when the person approves it. Overlapping edits get no offer. History links both revisions." AC-6 is merged into AC-4.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Staged proposal or new branch? â†’ A: Staged proposal in the same window; the branch is left out (Assumptions).
- Q: Does an edit to the hook count as an overlap? â†’ A: Yes, in the bars of the part. The part was made around the hook.
- Q: What if the person added their own track of the same role? â†’ A: No offer; a second bass or drums track would be a
  surprise. Making a new proposal says what is missing.
- Q: How are both versions linked, since a version has one parent here? â†’ A: The parent is the version it was placed on,
  and the history text names both.
- Q: Is the offer kept when the song changes again? â†’ A: It is checked again at every song change and again when chosen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep a good part after an unrelated edit (Priority: P1)

A musician likes a proposed bass and drum part. Meanwhile they added a note on another track. Accept is refused, because the
song changed. The studio now offers to prepare the same part on the current song. They choose it, read what will change, and
accept.

**Why this priority**: today the only way on is a new proposal with other notes, so a part the person liked is lost
through an edit that has nothing to do with it.

**Independent Test**: propose, edit another track, accept (refused), prepare again, accept.

**Acceptance Scenarios**:

1. **Given** a waiting part and an edit that touches nothing the part read or writes, **When** the person accepts, **Then** the
   part is refused as before, the song is unchanged, and an action to prepare it on the current song is shown.
2. **Given** that offer, **When** the person chooses it, **Then** nothing is committed: the same notes wait as a new proposal
   on the current version, with a report of tracks, bars, notes added and removed, and both versions.
3. **Given** the prepared proposal, **When** the person accepts it, **Then** one version is added that holds both the edit
   and the part, and its history text names the version the part was made on and the version it was placed on.
4. **Given** that accepted part, **When** the person undoes it, **Then** the song is as it was just before accepting, with
   the unrelated edit kept.

### User Story 2 - No offer when it would not be the same music (Priority: P1)

**Why this priority**: an offer that overwrites or clashes with newer work would be worse than no offer.

**Independent Test**: repeat with edits that overlap and check that no offer appears.

**Acceptance Scenarios**:

1. **Given** an edit to the chords, key, meter, tempo, sections, the hook notes or the part's own tracks in the bars of the
   part, **When** the person accepts, **Then** no offer is shown and the refusal says what changed where it is harmony.
2. **Given** the person has since added their own bass or drums track, **When** they accept the older part, **Then** no offer
   is shown.
3. **Given** placing the part would add clashes (the existing check after a merge) that neither the current song nor the part
   as it was first proposed had, **When** the person accepts, **Then** no offer is shown.

### Edge Cases

- The song changes while the offer is open: the offer is checked again when the song changes and again when it is chosen; if
  it no longer holds it disappears and the reason is shown.
- The song changes after preparing and before accepting: the same refusal and, if it still holds, the same offer.
- A track of the part was removed or locked meanwhile: no offer.
- The new track of another edit happens to have the same internal number as a track of the part: the part gets new numbers
  and the other track is not touched.
- The project is read-only: no offer.
- The same part is prepared more than once: the first version it was made on stays named.
- The song is opened without a song workspace: it works the same way, with version numbers in the history text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Accepting a part prepared on an older version MUST still be refused with the existing refusal, and nothing may
  be applied automatically.
- **FR-002**: After such a refusal the studio MUST offer to prepare the part on the current song only when all hold: nothing
  the part read changed in its bars (chords, key, meter and tempo, sections, its own tracks, the hook tracks), every existing
  track of the part is still there and unlocked, no track of the same role was added for a track the part would create, the
  existing clash check finds nothing that the current song or the part as first proposed did not already have, and the project is writable.
- **FR-003**: Choosing the offer MUST only stage a new proposal on the current version. It MUST hold the current song with
  the part's notes placed unchanged (start, length, pitch, velocity).
- **FR-004**: The staged proposal MUST come with a report: the tracks and bars, the number of notes added and removed, the
  version it was made on, the version it is placed on (by number), and that nothing changes until it is accepted.
- **FR-005**: The staged proposal MUST be accepted only by the person's Accept, through the same version and lock checks as
  any other proposal.
- **FR-006**: The added version MUST name both versions by their version number in its history text, and both numbers MUST
  be visible in the history list, which shows the first 80 characters.
- **FR-007**: When there is no offer, the existing way on (make a new proposal) MUST stay as it is. A reason given to the
  person MUST use the names shown in the studio: a track by its name, the form as "sections".
- **FR-008**: The offer MUST be reachable by keyboard and have an accessible name equal to its visible text.
- **FR-009**: No stored format, error code or existing version may change.

### Key Entities

- **Stale part**: a waiting proposal whose base version is no longer the current one.
- **Re-application**: the same notes placed on the current song, with its report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Versions added by refusing, offering and preparing: 0. By accepting: exactly 1.
- **SC-002**: After accepting, every note of the part and every note of the unrelated edit is in the song: 0 lost, 0 changed.
- **SC-003**: In each planted overlap of User Story 2: 0 offers.
- **SC-004**: The person reaches the same part on the current song in 2 actions after the refusal (prepare, accept).

## Assumptions

- The record also allows a new alternative branch instead of a staged proposal. The staged proposal is chosen; it is the
  smaller step and leaves no branch behind.
- The offer covers the Develop idea window, the only window that holds a scoped part with its base song. Left out: a register
  layout is computed again by reopening its window; composer session changes are merged and compared in the candidate windows.
- The record's test name `backlog.cap_0228.ac04_disjoint_stale_edit_rebased` is used for the new core check.

## Dependencies

MG-1238 (what a proposal read), MG-1239 (placing notes on the current version), MG-1623 (harmony named in the refusal).
