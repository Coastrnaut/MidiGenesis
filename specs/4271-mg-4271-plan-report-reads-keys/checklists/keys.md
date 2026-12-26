# Keys and Stored Reports Checklist: MG-4271

**Purpose**: Requirements quality of the key rule, the stored-report rule and the planted proof
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means a reviewer found the requirement well written, not that it is built.

## Requirement Clarity

- [ ] CHK001 - Is "the same key" defined so that every AC-1 and AC-2 pair has exactly one result (key note by sound, mode, no mode = major)? [Clarity, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is the treatment of relative keys (same notes, other tonic) stated rather than left to the reader? [Clarity, Spec §FR-002]
- [ ] CHK003 - Is it clear which text the report shows when the result is kept (the brief's words and the plan's words as written)? [Clarity, Spec §Edge Cases]

## Requirement Completeness

- [ ] CHK004 - Are other modes on the same note (dorian, mixolydian) covered by the rule? [Completeness, Spec §Edge Cases]
- [ ] CHK005 - Is the status line's behaviour stated for both results (named only when changed)? [Completeness, Spec §FR-003]
- [ ] CHK006 - Is a brief key that cannot be read as a key given a defined result? [Completeness, Spec §FR-004]

## Stored Reports

- [ ] CHK007 - Does the spec say that a stored report is never brought up to the new rule, even when today's rule disagrees? [Consistency, Spec §FR-005, §US3]
- [ ] CHK008 - Is "keeps its bytes" measurable (which report, compared with what)? [Measurability, Spec §FR-006, §SC-003]

## Acceptance Criteria Quality

- [ ] CHK009 - Does the plant requirement name the fault it reintroduces and the test that must go red? [Measurability, Spec §FR-007, §SC-002]
- [ ] CHK010 - Do the success criteria count every pair of AC-1 and AC-2 (6 of 6) with no pair missing? [Coverage, Spec §SC-001]

## Notes

- `/speckit-implement` reads this checklist's state but never changes its markers.
