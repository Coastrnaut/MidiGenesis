# Feature Specification: A finding counts as resolved only when its bars changed as requested (MG-3333)

**Feature Branch**: `feat/g-critique-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3333, full-review group DRAFT-CRIT-LOCAL-REPAIR (started under owner decision 323), three asks with
one text (CX016-0002, CX016-0005, codex-wave-027:9/child): "finding resolved only when target bar events changed as
requested".

## Clarifications

### Session 2026-12-21

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: Does a change in only the plan or a control (no note) in the cited bars count? → A: No; only note events count, as the ask says "events changed" and the critique metrics read notes.
- Q: When one citation is cited by several kept rounds, which round decides? → A: The first kept round in record order that resolves it; if none does, the first round's reason is listed (one entry per citation, as today).
- Q: Does the not-resolved list change the "no longer flagged" wording? → A: Resolved entries keep "no longer flagged at this version"; not-resolved entries read "no longer flagged at this version, not counted as resolved: <reason>".

## Scope of this feature

Before this feature the reviewer dashboard (MG-480) lists every finding that a kept critique round (MG-374) cited and that
is no longer measured on the current version as "no longer flagged", and counts it as resolved. A finding can stop being
flagged for reasons that have nothing to do with the round: a change elsewhere moved the typical value, the slice
boundaries moved, or the round changed other bars. No passed feature checks that the round actually changed the cited
bars. All three asks are built here; none is met by an earlier feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Resolved means the cited bars were changed as asked (Priority: P1)

A musician opens the reviewer dashboard after a critique loop ran. A finding the loop worked on is no longer flagged. The
dashboard counts it as resolved only when the round that cited it changed notes in the cited bars (on the cited track,
for a track finding) and moved the cited deviation toward the typical value. Otherwise it is listed as "no longer
flagged, not counted as resolved" with the reason, so the musician does not take an unrelated change for a repair.

**Why this priority**: It is the whole acceptance (all three asks).

**Independent Test**: A song, a critique round whose stored version changed notes in bars 9-10 citing a finding of bars
9-10 with deviation 0.4 before and 0.1 after: counted resolved. The same round citing bars 3-4: not resolved, reason "the
round changed no note in bars 3-4". A round whose deviation went from 0.4 to 0.5: not resolved, reason "the deviation did
not move toward the typical value". A round with no stored version: not resolved, reason "the round stored no version to
compare".

**Acceptance Scenarios**:

1. **Given** a kept round with a stored version that changed notes inside the cited bars (and track) and a deviation whose size fell, **When** the dashboard is built and the finding is no longer measured, **Then** it is listed and counted as resolved.
2. **Given** a kept round whose stored version changed notes only outside the cited bars, **When** the dashboard is built, **Then** the finding is not counted as resolved and is listed as no longer flagged with the reason naming the bars.
3. **Given** a kept round whose cited deviation did not get smaller in size, **When** the dashboard is built, **Then** the finding is not counted as resolved, with that reason.
4. **Given** a kept round with no stored version, or whose versions cannot be read, **When** the dashboard is built, **Then** the finding is not counted as resolved, with that reason, and nothing else of the dashboard changes.

### Edge Cases

- A track finding: only notes of that track count; a bar or phrase finding (no track) counts notes of every track.
- A note moved out of the bars counts as a change in the bars (its old onset was inside); a note moved into the bars counts too (its new onset is inside).
- Two kept rounds of one loop: the second round is compared with the first round's version, not with the loop's base, so a change made by the first round is not credited to the second.
- A round that changed the plan only (no note changed): not resolved, reason "the round changed no note in bars ...".
- One citation cited by several kept rounds: one entry; the first round that resolves it decides, else the first round's reason is listed.
- A finding still measured: it stays an unresolved finding as before (targeted by the round); this feature changes only the "no longer flagged" list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every kept critique round whose cited finding is no longer measured, the dashboard MUST decide whether the finding is resolved from the round's own version change: the version the round stored against the version it started from.
- **FR-002**: The version a round started from MUST be the stored version of the previous kept round of the same loop and task, or, for the first kept round, the version the round's stored version was made from (its first parent).
- **FR-003**: The change MUST count only notes added, removed or changed whose onset (before or after the change) lies in the cited bars, and, for a track finding, on the cited track.
- **FR-004**: The change MUST be as requested: the size of the cited deviation after the round is smaller than before it.
- **FR-005**: A finding meeting FR-003 and FR-004 MUST be listed and counted as resolved; any other MUST be listed as "no longer flagged, not counted as resolved" with exactly one reason: no stored version to compare, the versions cannot be read, no note changed in the cited bars, or the deviation did not move toward the typical value (checked in that order).
- **FR-006**: The dashboard's resolved count MUST equal the size of the resolved list; the not-resolved list has its own count in the counts text.
- **FR-007**: The reviewer dashboard panel MUST show not-resolved entries with the state "not counted as resolved" and the reason in their accessible text; the existing keyboard route of the findings tree reaches them; no new control or shortcut is added.
- **FR-008**: The dashboard MUST stay read-only and offline: nothing is stored or sent, and no measurement is recomputed beyond what it already does.

### Key Entities

- **Round change**: the notes a kept round added, removed or changed, with their bars and tracks.
- **Not-resolved entry**: a no-longer-flagged finding of a kept round, with its round reference and one reason.

## Success Criteria *(mandatory)*

- **SC-001**: In the test song, 100% of rounds that changed the cited bars as asked are counted resolved, and 0 rounds that changed other bars, made the deviation worse, or stored no version are counted resolved.
- **SC-002**: Each of the four reasons is produced by one planted round in the test.
- **SC-003**: The resolved count plus the not-resolved count equals the number of distinct no-longer-measured citations of kept rounds.

## Assumptions

- "As requested" means the round's own target: a critique round asks for the cited deviation to shrink (MG-219), so a smaller absolute deviation is the request met.
- Kept rounds written by the durable loop store their cumulative version as a candidate whose first parent is the loop's base (MG-329); older synthetic records without a version are reported, not guessed.
- Track and bar of a note are read from the version holding it (before for removed notes, after for added notes, both for changed notes).
