# Retry on Click Requirements Checklist: MG-1299

**Purpose**: Unit tests for the requirements of the length-stop reason and the person-only Retry (no automatic resend, consent per send, reason privacy, old records, plant)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the stored facts of a length-stop failure (code, reason, stop facts) listed completely? [Completeness, Spec §FR-001] (reader ae11, 2026-12-23)
- [x] CHK002 - Is the presented content (state, heading, reason, Retry availability) specified? [Completeness, Spec §FR-002, User Story 1] (reader ae11, 2026-12-23)
- [x] CHK003 - Are all refusal cases of Retry listed with "nothing is sent"? [Completeness, Spec §FR-005] (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK004 - Is the scripted length stop defined with concrete numbers (8128 reasoning tokens, total output tokens)? [Clarity, Spec §User Story 1] (reader ae11, 2026-12-23)
- [x] CHK005 - Is "zero sends until click" bounded by a concrete waiting time and the reopen case? [Clarity, Spec §User Story 2, SC-002] (reader ae11, 2026-12-23)
- [x] CHK006 - Is it clear whether a retry is a new request or a new send of the same request? [Clarity, Spec §Clarifications] (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK007 - Are the states offering Retry consistent between the edge cases, FR-005 and the clarifications? [Consistency] (reader ae11, 2026-12-23)
- [x] CHK008 - Is the reason wording consistent with MG-1293's rule (reasoning share only when reported, no cause asserted)? [Consistency, Spec §User Story 1] (reader ae11, 2026-12-23)
- [x] CHK009 - Is the relation to MG-1297's revise of failed requests stated without conflict? [Consistency, Spec §Shared with] (reader ae11, 2026-12-23)

## No automatic resend and consent

- [x] CHK010 - Is "no component resends by itself" stated for immediate, delayed and reopen cases? [Spec §FR-003] (reader ae11, 2026-12-23)
- [x] CHK011 - Is consent required for every retry, not only the first send? [Spec §FR-004] (reader ae11, 2026-12-23)
- [x] CHK012 - Is each retry required to pass the same budget and audit path as a first send? [Spec §FR-009] (reader ae11, 2026-12-23)
- [x] CHK013 - Is the retry required to be recorded before it is sent (durable before send)? [Spec §FR-004] (reader ae11, 2026-12-23)

## Reason privacy

- [x] CHK014 - Are the forbidden contents of the stored reason (prompt, answer, key, path) and its size bound stated? [Spec §FR-007] (reader ae11, 2026-12-23)

## Old records

- [x] CHK015 - Is the reading of records written before this feature specified, including whether Retry is offered for them? [Coverage, Spec §Edge Cases, FR-006] (reader ae11, 2026-12-23)
- [x] CHK016 - Is it measurable that old records read back identically? [Measurability, Spec §SC-005] (reader ae11, 2026-12-23)

## Plant and acceptance

- [x] CHK017 - Is the delayed automatic retry plant described concretely (what it does, how detection is judged)? [Spec §User Story 3, FR-008] (reader ae11, 2026-12-23)
- [x] CHK018 - Are the call counts before and after the click independent of the feature's own view? [Measurability, Spec §User Story 2] (reader ae11, 2026-12-23)
- [x] CHK019 - Is the studio window part marked as a GUI split? [Scope, Spec §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK020 - Is every success criterion traceable to an FR and a scenario? [Traceability, Spec §Traceability] (reader ae11, 2026-12-23)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
