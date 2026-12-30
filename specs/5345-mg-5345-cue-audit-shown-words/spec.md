# Feature Specification: The check for colour-only states judges the words that the window shows

**Feature Branch**: `feat/g18-small-faults-2` (ledger id MG-5345, spec folder `specs/5345-mg-5345-cue-audit-shown-words`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5345; `audit-700/window-faults.md` 4. It mends FR-001 of MG-532: the text of a cue comes from the same place as what is drawn.

## Background (facts at a928a31e2d)

A person who can't tell colours apart needs another sign for every state. MG-532 checks this with a list of all states and the words drawn for each.
For the state of AI work the list holds words of its own: "stale: staged", which no view shows. The overlay says "staged" and "(prepared against an
older version)"; the approvals list says "stale: the song changed" or "waiting" and isn't in the check at all. Eight states that the overlay can show
are missing too: not_staged, restaged, withdrawn, applied, done, failed, skipped and unreadable. So a later change that gives two states the same
words would pass unseen. Today every state has its own words; nothing is wrong on the screen.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Do the shown words change? → A: No, not one. Only the check learns them.
- Q: How does the check know them? → A: The views and the check take the words from one place.
- Q: Which states does the overlay list hold? → A: Those of MG-532, the eight missing ones, and the older work.
- Q: Are the additions of the approvals list (", your edit", ", replaced by ...") states of their own? → A: No. They stand behind "waiting" or
  "stale" and are words already.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A state that only colour tells apart is found before it reaches a person (Priority: P1)

**Why this priority**: it is what the check is for.

**Independent Test**: the check's words are looked up in the overlay and in the approvals list.

**Acceptance Scenarios**:

1. **Given** AI work that was prepared against an older version, **When** the overlay lists it, **Then** the words that the check holds for that state
   stand there.
2. **Given** a waiting and a stale entry in the approvals list, **When** the check's words are compared with theirs, **Then** each entry begins with
   the words for its state.
3. **Given** a list in which a stale approval has the words of a waiting one, **When** it is checked, **Then** exactly this pair is reported.
4. **Given** every status that a stored proposal can have, **When** the check's list is read, **Then** it holds that status.

### Edge Cases

- A cell of the overlay's grid names role and status, not that the work is older. No colour says so either; the lines below the grid and the spoken
  text do. Not changed here.
- A status word that this version doesn't know (a song from a newer version): the overlay shows it as it is stored; the check can't know it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check's words for the overlay's older work, and for a waiting and a stale approval, MUST be the ones that the views show, taken from
  one place.
- **FR-002**: The approvals list MUST be one of the checked surfaces.
- **FR-003**: The check's list MUST hold every status that a stored proposal or task of a run can have.
- **FR-004**: Every state in the list MUST differ from every other one of its surface and kind by outline, pattern or words, in all three themes.
- **FR-005**: The words on the screen, in the spoken texts and in stored files MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 shown phrases (older work, waiting, stale) are the check's own (before: 0).
- **SC-002**: 6 of 6 proposal statuses are in the list (before: 2).
- **SC-003**: 0 pairs of states that differ by colour alone; a planted pair is reported.

## Assumptions

- The sample picture of all states gets one more row and more tiles. It is drawn only in tests; no stored picture of it exists.
- Nothing is sent, stored or asked; there is no privacy effect.
