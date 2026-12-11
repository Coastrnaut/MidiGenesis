# Contract Requirements Checklist: First-song task path audit (MG-1074)

**Purpose**: Unit tests for the requirements of the Compose-page export, the task log, offline and no-overwrite rules,
the Professional superset and keyboard reachability
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/](../contracts/)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact set of files written by Export MIDI on the Compose page specified? [Completeness, Spec §Clarifications, §FR-003]
- [x] CHK002 - Are the flow states in which Export MIDI is offered, and those in which it is not, fully enumerated? [Completeness, Spec §FR-001]
- [x] CHK003 - Are requirements defined for a non-writable folder or a failed write (message, nothing left, song intact)? [Completeness, Spec §Edge Cases, contracts/first-song-flow.md]
- [x] CHK004 - Are the task log's fields and schema id named in one place the test can follow? [Completeness, Spec §FR-008, contracts/task-log.md]
- [x] CHK005 - Is the content of the recorded Professional "before" list (actions, docks, shortcuts) and the time it is recorded specified? [Completeness, Spec §FR-006, Plan R5]
- [x] CHK006 - Is the location and format of the task-path inventory specified? [Completeness, Spec §FR-005, Plan §Project Structure]

## Requirement Clarity

- [x] CHK007 - Is "one interaction" defined so the step count is reproducible? [Clarity, Spec §FR-008]
- [x] CHK008 - Is the source of the "before" interaction count for the Compose path defined unambiguously? [Clarity, Spec §SC-002]
- [x] CHK009 - Is "redundant step" defined with a rule that decides removal? [Clarity, Spec §FR-006]
- [x] CHK010 - Is "song unchanged" after export stated in measurable terms (song, revision, selection, locks)? [Clarity, Spec §FR-002]
- [x] CHK011 - Is "notes equal" between exported file and song defined by named note fields? [Clarity, Spec §FR-009]
- [x] CHK012 - Is "software-observed friction" limited to named event kinds? [Clarity, Spec §US4, contracts/task-log.md]

## Requirement Consistency

- [x] CHK013 - Do User Story 1 scenario 4 and FR-002 describe the same existing-destination rule? [Consistency, Spec §US1, §FR-002]
- [x] CHK014 - Is "Export not offered while Creating" (FR-001) consistent with the edge case of export chosen during a job? [Consistency, Spec §FR-001, §Edge Cases]
- [x] CHK015 - Are the keyboard guide wording (FR-007) and the no-unbound-key rule consistent with "no new global shortcut"? [Consistency, Spec §FR-007, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK016 - Are zero pointer events and zero outbound connections stated as measurable outcomes? [Measurability, Spec §SC-001]
- [x] CHK017 - Is the Professional superset outcome expressed as a checkable percentage against a frozen list? [Measurability, Spec §SC-003]

## Non-Functional (privacy, honesty, accessibility)

- [x] CHK018 - Does the spec forbid full paths in the page status and personal data in the log? [Privacy, Spec §US1 scenario 2, contracts]
- [x] CHK019 - Are human task time, confusion and friction required to read "not evaluated" with no simulated participant? [Honesty, Spec §FR-008, §SC-004]
- [x] CHK020 - Is keyboard reachability of Export MIDI (Tab order, Space, accessible name) specified? [Accessibility, Spec §Clarifications, contracts/first-song-flow.md]

## Dependencies & Assumptions

- [x] CHK021 - Are MG-1055/MG-1072 effects on the Professional surface and the MG-1095 ownership of the manual part stated? [Assumption, Spec §Assumptions]
- [x] CHK022 - Is a bound on waiting for the compose job stated so the automated run cannot hang? [Gap, Plan §Technical Context]

## Notes

- Review 2026-12-10 (agent evaluation at the lead's request): CHK008 fixed (SC-002 names the menu route measured in
  the same run), CHK009 fixed (FR-006 defines a redundant step), CHK022 fixed (FR-008 bounds the job wait at 120 s);
  every other item met as written. 22/22.

- `/speckit-implement` reads checklist state but does not change markers.
