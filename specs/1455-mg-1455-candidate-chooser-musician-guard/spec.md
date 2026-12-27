# Feature Specification: Quarantined candidates in the diagnostics inbox (MG-1455, CAP-0134)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1455 "candidate chooser, musician: guard". AC-1: a failed (quarantined) candidate appears in a diagnostics part of the inbox; each failure is linked to a bar; unusable music cannot be approved. Test `backlog.cap_0134.ac01_quarantine_failed_candidate_diagnost`; planted fault: an inbox where the quarantine step is skipped.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Which results count as "failed candidates"? → A: Only results recorded with the quarantined outcome; accepted and summarized results are unchanged.
- Q: Which bar is shown for a failure about a removed or modified note? → A: The bar of that note's start in the task's base version; for an added note, the bar of its proposed start; bars counted from 1.
- Q: Is the diagnostics list per session or for the whole song? → A: For the whole song, across the same sessions the inbox already reads, sorted like the inbox (stage, first bar, queue order, time).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See why a candidate failed, at the bar where it failed (Priority: P1)

A musician asked a role for a change. The returned music broke a rule (a note outside the task's bars, a locked note changed, a pitch out of range). Today the result is quarantined and recorded, but the musician only sees it is missing. With this feature, the inbox shows the failed result in a separate diagnostics list, with each failure as a short readable line and the bar it concerns, and offers no approve action for it.

**Why this priority**: it is the whole capability: understanding a failure without risking that broken music reaches the song.

**Independent Test**: record one accepted and one quarantined result for two tasks of a session; build the inbox; the quarantined one is in the diagnostics list with its failures and bars, not among the approvable items; approving it is refused and main is unchanged.

**Acceptance Scenarios**:

1. **Given** a task whose result was quarantined for a note outside its bars, **When** the inbox is built, **Then** the diagnostics list holds one entry for that task naming the role, the task's bars, each failure's code and readable text, and the bar of the failing note.
2. **Given** that diagnostics entry, **When** the person tries to approve it, **Then** the request is refused with a clear reason and no branch, version or decision record changes.
3. **Given** a quarantined failure that is not about one note (for example "the response is not valid JSON"), **When** listed, **Then** it shows "no bar" rather than a guessed bar.
4. **Given** an inbox where the quarantine step is skipped (planted fault), **When** the test runs, **Then** the failing result shows up as approvable or without bars and the test fails.

### Edge Cases

- A result recorded before this feature (no bar stored with its failures): listed with "no bar" and the failure code alone as its text; nothing is recomputed from model text, and the stored record is not rewritten.
- Many failures: the list keeps the stored order and the stored truncation notice ("more issues were found than are kept").
- A later accepted result for the same task: the task's diagnostics entry stays listed (history), marked "superseded by a later result", still not approvable.
- A session that cannot be read: reported in the inbox notes as today.
- A mock-provider result: labelled as mock; it never counts as a real model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inbox MUST list every quarantined result of the sessions it reads in a diagnostics list separate from the approvable items.
- **FR-002**: Each diagnostics entry MUST name the session, task, role, task bars, provider profile, model label and mock flag, and each failure's code and fixed readable text (never model text).
- **FR-003**: Each failure about one note or entry MUST carry the 1-based bar it concerns, taken when the result is checked and stored with the outcome; failures without a single position MUST say "no bar".
- **FR-004**: Approve or revise on a diagnostics entry MUST be refused with nothing written; reject is not offered either (the result was never a candidate).
- **FR-005**: Stored outcome records from before this feature MUST read unchanged and show "no bar"; existing approvable items and their order MUST be unchanged.
- **FR-006**: No provider is called by listing or refusing; tests use stored fixtures only.

### Key Entities

- **Diagnostics entry**: one quarantined result of one task: session, task, role, bars, provider label, mock flag, failures, superseded flag.
- **Failure line**: code, readable text, bar or "no bar".

## Success Criteria *(mandatory)*

- **SC-001**: In the test fixture, 100% of quarantined results appear in the diagnostics list and 0 among approvable items.
- **SC-002**: Every note-level failure in the fixture shows the correct bar (checked against the planted bar numbers); every other failure shows "no bar".
- **SC-003**: 0 approvals succeed on diagnostics entries; main's head is byte-identical before and after.

## Assumptions

- The studio's display of the diagnostics list is a split for the studio window slot (MG-1455 part 2, src/gui); this feature delivers the list and the refusal in the core and its text view.
- Effort about 2-3 hours; no further split.
- No metric registry rows and nothing the CHART reads.
