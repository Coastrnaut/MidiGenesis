# Feature Specification: Proposal screen shows why a candidate cannot be applied (MG-3012)

**Feature Branch**: `feat/r7-g029-song`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3012, capability workspace-locks: proposal screen. Acceptance: "reason shown; nothing applied"; a planted run
where it does not hold must be rejected.

## Clarifications

### Session 2026-12-22

- Q: When several reasons apply at once, does the screen show all of them or one? → A: One: the first in Apply's order of checks, so the answer always equals what Apply would refuse with.
- Q: Does asking look at the saved candidates again first, in case another window applied one? → A: Yes, it re-reads them first, as Apply does.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reason before pressing Apply (Priority: P1)

A person looks at a kept candidate on the proposal screen. If it cannot be applied (the song changed since it was made,
another version of the same part was already approved, it was already applied, it is an older listed-only record, the
version it was made on is gone, it no longer matches its record, it is being applied in another window, a chart patch
recheck fails), the screen shows the reason in plain words before the person presses Apply. Asking never changes the
song or the candidate.

**Why this priority**: it is the acceptance: the reason is shown and nothing is applied.

**Independent Test**: plant each case; asking returns "cannot apply" with its code and a non-empty reason; the song's
current version, the candidate's state, the stored events and the approvals are identical before and after asking.

**Acceptance Scenarios**:

1. **Given** a candidate made before the song changed, **When** the screen asks, **Then** the answer is "cannot apply",
   code `candidate.stale`, with a plain reason, and nothing is stored.
2. **Given** an applicable candidate, **When** the screen asks, **Then** the answer is "can apply" and the candidate is
   still open (not held for applying).
3. **Given** a candidate the answer says cannot be applied, **When** the person presses Apply anyway, **Then** Apply refuses
   with the same code and the song is unchanged.

---

### User Story 2 - Only the person applies (Priority: P2)

When the screen asks on behalf of an agent or the system, the answer is "cannot apply" with code
`candidate.person_only`, because only the person applies a candidate.

**Independent Test**: ask as an agent; the answer is `candidate.person_only`; nothing is stored.

### Edge Cases

- An unknown candidate id: "cannot apply", `candidate.unknown`.
- A candidate being applied at the same moment (held): `candidate.reserved`.
- Asking twice in a row gives the same answer (asking holds nothing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The proposal screen MUST be able to ask whether a kept candidate can be applied by a given actor, without
  applying it.
- **FR-002**: When it cannot be applied, the answer MUST carry the same code Apply would refuse with (`candidate.person_only`,
  `candidate.unknown`, `candidate.legacy`, `candidate.orphan`, the chart patch recheck codes `chart.patch.locked`, `chart.patch.stale_base`, `chart.patch.source_mismatch`, `chart.patch.block_changed`, `chart.patch.not_reproduced`, `candidate.altered`,
  `candidate.applied`, `candidate.reserved`, `candidate.sibling_approved`, `candidate.stale`) and a non-empty plain reason.
- **FR-003**: Asking MUST change nothing: no new song version, no reservation, no approval, no stored event.
- **FR-004**: Apply's refusals and their codes MUST be unchanged; Apply and the question MUST use one shared list of checks
  in the same order.
- **FR-005**: Test `backlog.mg3012.ac01_reason_shown_nothing_applied` MUST pass, and MUST fail under a planted fault (the
  question skips the song-changed check).
- **FR-006**: The answer MUST give the first failing check only, in Apply's order, after re-reading the saved candidates.

### Key Entities

- **Apply answer**: can apply (yes/no), code (when no), reason (plain words, when no).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each planted case, the answer names its code and a non-empty reason, and 0 versions, events, approvals
  or reservations are added.
- **SC-002**: For each planted case, Apply refuses with the same code as the answer.
- **SC-003**: An applicable candidate answers "can apply" and can then be applied once.
- **SC-004**: The planted fault is caught by the test.

## Assumptions

- The studio proposal window that displays the answer next to the Apply button is a follow-up in the studio GUI area
  (slot 8); this feature gives it the answer.
- Qt-free core, no provider call, no network, no metric rows, no stored format change (new-songs-only: nothing stored).
