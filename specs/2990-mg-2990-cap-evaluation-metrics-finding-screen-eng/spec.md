# Feature Specification: MG-2990 Findings screen: bar anchor and "fix removed the fact"

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2990-mg-2990-cap-evaluation-metrics-finding-screen-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2990: on the findings screen each finding is anchored to its bar, and when a later edit removes the fact the finding cites, the screen shows that the fix removed it; a planted run where it does not must be rejected."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How is the "revision of removal" found? → A: Walk the branch history from the recorded revision towards the head and take the first revision in which a cited note is absent; the walk is capped at 500 revisions, beyond which the status names the head and says "removed by or before".
- Q: Does a note count as present when it was moved or changed? → A: Presence is by note id only (as MG-472 and MG-2526 resolve cited notes); a changed note with the same id counts as present.
- Q: Is the status built for every view? → A: Only when asked (an opt-in call or flag on the view); the default view and its text stay byte-identical.
- Q: How is the anchor worded? → A: "TRACK, bar N" (or "bars N-M") followed by "(recorded at revision R)", R being the short revision id; whole-song findings keep "whole song".

### Session 2026-12-31

Documented, reversible defaults found while building.

- Q: A cited note is deleted, put back and deleted again: which revision removed it? → A: The last deletion. The removal
  that was undone did not remove the fact for good, so FR-003 counts from the newest revision that still holds the note.
- Q: Several cited notes went in different revisions: which one is named? → A: Each one, oldest first, with its own notes;
  naming only the first would say that all of them went there.
- Q: How does a whole-song finding read? → A: "TRACK, whole song", as the findings view writes it since MG-2243, with the
  recorded revision behind it.

## User Scenarios & Testing *(mandatory)*

The MG-472 agent findings view lists stored findings with a navigation target, and MG-2526 resolves a finding on the
revision it was made on and tells when the branch head has moved. A producer who fixes a finding still cannot see, on
the findings screen, that the fix removed what the finding was about: the finding's anchor moves or disappears with
the edit, and no line says "fixed".

### User Story 1 - The anchor stays on its bar (Priority: P1)

A producer reads a finding about bar 6 and edits the song. The finding still says bar 6 (its recorded anchor), whatever
was changed since.

**Why this priority**: half of the ledger's acceptance; the anchor is what a fix is checked against.

**Independent Test**: a session with a finding on Bass bar 6 citing note 12; deleting bars 1-2 of another track and
deleting note 12 leaves the anchor text "Bass, bar 6" unchanged.

**Acceptance Scenarios**:

1. **Given** a finding on Bass bar 6, **When** any later edit is made, **Then** its anchor still reads bar 6 and names the revision it was recorded on.
2. **Given** a whole-song finding, **Then** its anchor reads "whole song" as today.

---

### User Story 2 - The screen shows that a fix removed the fact (Priority: P1)

After the producer deletes or changes the notes a finding cites, the findings screen marks the finding "fact removed"
and says by which revision and which cited notes are gone.

**Why this priority**: the other half of the acceptance.

**Independent Test**: the same session; after note 12 is deleted the finding shows "fact removed at revision R: cited
note 12 no longer present"; before the edit it shows "fact present".

**Acceptance Scenarios**:

1. **Given** cited notes all present at the head, **Then** the status is "fact present".
2. **Given** some cited notes missing at the head but present at the recorded revision, **Then** the status is "fact partly removed" listing the missing notes and the first revision where they were gone.
3. **Given** every cited note missing, **Then** the status is "fact removed" with that revision.
4. **Given** a finding that cites no notes, **Then** the status is "cannot tell: no cited notes" (nothing is recomputed).
5. **Given** a planted status that ignores the edit (resolved on the recorded revision only), **Then** the test rejects it.

### Edge Cases

- A cited note deleted and later restored with the same id: status follows the head ("fact present"); the removal revision is reported only for notes missing at the head.
- The recorded revision no longer exists in storage: status "cannot tell: recorded revision not available"; the recorded revision is not on the view's branch: "cannot tell: recorded revision not on this branch".
- Metric findings are never re-measured; their status rests on cited notes only.
- More than one branch: status is computed on the view's branch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each finding MUST keep its recorded anchor (track, first bar, bars) and the revision it was resolved on (the revision of the findings view it was shown in, MG-2526), independent of later edits.
- **FR-002**: Each finding MUST carry a fix status: fact present, fact partly removed, fact removed, or cannot tell (with the reason), computed by comparing its cited notes at the recorded revision and at the head of the view's branch.
- **FR-003**: for each removed note the status MUST name the revision on the branch that removed it: the one after the newest revision, from the recorded one on, that still holds the note.
- **FR-004**: Nothing is recomputed or measured; no metric runs; storage is read only; no provider is contacted.
- **FR-005**: The existing findings view text, its order and stored findings stay unchanged; the status is an added, opt-in part of the view.
- **FR-006**: No metric registry row, metric value or CHART input changes.

### Key Entities

- **Anchor**: track, first bar, bars, recorded revision.
- **Fix status**: kind (present | partly_removed | removed | cannot_tell), removed notes, revision of removal, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted session gives "fact present" before the edit and "fact removed at revision R: cited note 12 no longer present" after it, with the anchor "Bass, bar 6" both times (backlog.mg_2990.ac01_anchor_fix_removed).
- **SC-002**: A planted status built without looking at the head is rejected (backlog.mg_2990.ac01_planted).
- **SC-003**: The status for a session with 64 findings and 50 revisions is built in under 1 second.

## Assumptions

- "Fact" means the cited notes of the finding; findings without cited notes cannot be checked without re-measuring, which this feature does not do.
- Revisions are the saved revisions of the session's branch (MG-2526).

## Notes

- **GUI split (studio window slot)**: showing the status and anchor in the agent findings panel (`src/gui/agent_findings_panel.h`) is a separate split for the studio window slot.
