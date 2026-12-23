# Feature Specification: Paused work shown apart from failed composition (MG-1592)

**Feature Branch**: `feat/b1000-roles-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger MG-1592, role orchestration, musician: interact (source CAP-0216).

Ledger acceptance (verbatim):
- AC-1: separate paused work failed composition: paused bounded work and sections with candidates shown. Test backlog.cap_0216.ac01_separate_paused_work_failed_composit [fail: planted: run.stage-status where the separate paused work failed composition step is skipped, so "paused bounded work and sections with candidates shown" does not hold]

## Clarifications

### Session 2026-12-12

Unattended run: the feature agent took the recommended answer for each question.

- Q: Is a song with paused and failed parts paused? → A: No, it is not complete. Paused means that nothing went wrong (FR-001).
- Q: Is a cancel a pause? → A: Yes: the person stopped it and nothing failed. The text says cancelled, so the person recognises their own action (FR-004, FR-005).
- Q: What does a section show? → A: Label, bars, the number of ranges planned, written, paused, failed and left empty, and the draft with the written ones (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Paused is not failed (Priority: P1)

A musician's song stops because a limit they set was reached, or because they cancelled it. Nothing went wrong: the
parts written so far are good and stored. The status must say paused, list what was not written, and show the sections
that already have something to listen to. Only real errors may be called failed.

**Why this priority**: a person who reads "failed" throws away good work. A person who reads "paused" raises the limit.

**Independent Test**: CTest `backlog.cap_0216.ac01_separate_paused_work_failed_composit`.

**Acceptance Scenarios**:

1. **Given** a song whose budget ends halfway, **When** its status is shown, **Then** it says paused, names the limit,
   lists the bar ranges not written, and lists each section with its written ranges and its stored draft.
2. **Given** a song in which one answer stayed unusable and the budget also ended, **When** its status is shown,
   **Then** paused parts and failed parts are in two separate lists, and the song is not called only paused.
3. **Given** a song with a failed part only, **When** its status is shown, **Then** no part is called paused.
4. **Given** the planted version that puts paused parts with the failed ones, **When** the test runs, **Then** it fails.

### User Story 2 - The song flow shows the sections waiting for a decision (Priority: P2)

After a generation ends in the AI song flow, the person sees for each section how many changes wait for a decision, also
when the generation was stopped early.

**Independent Test**: the same CTest, case `sections`.

**Acceptance Scenarios**:

1. **Given** two waiting changes in the verse and one in the chorus, **When** the generation stops at its step limit,
   **Then** the text says paused, names the roles that did not run, and shows "Verse: 2" and "Chorus: 1".
2. **Given** a failed generation with waiting changes, **Then** the text says failed and still shows those sections.

### Edge Cases

- Nothing written before the pause: the text says paused and that no section has a draft yet.
- A change that touches several sections counts once in each of them. A change without bars counts as whole song.
- A request in flight when the person cancels: its outcome is unknown. The existing message about a possible charge stays.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The full-song outcome is paused when every missing part was stopped by a limit or by the person. It is not
  complete when at least one part is missing for another reason.
- **FR-002**: The result separates paused parts from failed parts, in the data and in the text.
- **FR-003**: The result lists every section: label, bars, bar ranges planned, written, paused, failed and left empty,
  and the draft that holds the written ones (none when nothing was written). Parts never asked for after a refusal
  (MG-1370) count as failed.
- **FR-004**: The text of a paused song says what stopped it and that the stored parts are kept. It never says failed.
- **FR-005**: The song flow's last step says paused for a step limit or a cancel, failed for an error, and in both cases
  lists the sections with changes waiting for a decision.
- **FR-006**: Nothing resumes or is sent by showing a status.

### Key Entities

- **Section state**: label, bars, counts per state, draft.

## Success Criteria *(mandatory)*

- **SC-001**: For a planted budget stop, 100% of the unwritten ranges are in the paused list and 0 in the failed list.
- **SC-002**: The sum of written, paused, failed and empty ranges equals the planned ranges for every section.
- **SC-003**: In the planted mixed song the two lists have no range in common.

## Assumptions

- Builds on the missing parts of MG-4432.
- Full-song composition has no resume today. The text therefore offers "compose again with a higher limit", not resume.
