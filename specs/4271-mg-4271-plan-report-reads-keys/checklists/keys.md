# Keys and Stored Reports Checklist: MG-4271

**Purpose**: Requirements quality of the key rule, the stored-report rule and the planted proof
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means a reviewer found the requirement well written, not that it is built.

## Requirement Clarity

- [x] CHK001 - Is "the same key" defined so that every AC-1 and AC-2 pair has exactly one result (key note by sound, mode, no mode = major)? [Clarity, Spec §FR-001, §FR-002] (judge 2026-12-26: met, §FR-001 and §Clarifications Q1: same note by sound, same mode, no mode = major; with §FR-002 each AC-1/AC-2 pair has one result)
- [x] CHK002 - Is the treatment of relative keys (same notes, other tonic) stated rather than left to the reader? [Clarity, Spec §FR-002] (judge 2026-12-26: met, §FR-002 "relative keys included" and §Clarifications Q1 (D minor and F major are changed))
- [x] CHK003 - Is it clear which text the report shows when the result is kept (the brief's words and the plan's words as written)? [Clarity, Spec §Edge Cases] (judge 2026-12-26: met, §Edge Cases: the brief's text and the plan's text are shown as written; only the result follows the key rule)

## Requirement Completeness

- [x] CHK004 - Are other modes on the same note (dorian, mixolydian) covered by the rule? [Completeness, Spec §Edge Cases] (judge 2026-12-26: met, §Edge Cases "E dorian against E minor is changed" and §FR-002 "the mode differs" covers any other mode)
- [x] CHK005 - Is the status line's behaviour stated for both results (named only when changed)? [Completeness, Spec §FR-003] (judge 2026-12-26: met, §FR-003 names the key in the status line only when the result is changed; §US1/§US2 independent tests cover both)
- [x] CHK006 - Is a brief key that cannot be read as a key given a defined result? [Completeness, Spec §FR-004] (judge 2026-12-26: met, §FR-004 and §Clarifications Q2: compared as words, as before)

## Stored Reports

- [x] CHK007 - Does the spec say that a stored report is never brought up to the new rule, even when today's rule disagrees? [Consistency, Spec §FR-005, §US3] (judge 2026-12-26: met, §Clarifications Q3, §FR-005 and §US3 scenario 1: shown as written even when today's rule would differ)
- [x] CHK008 - Is "keeps its bytes" measurable (which report, compared with what)? [Measurability, Spec §FR-006, §SC-003] (judge 2026-12-26: met, §FR-006, §Clarifications Q4, §US3 scenarios 1-2 and §SC-003: equal-text report vs its pre-MG-3986 bytes, stored report read and rewritten vs itself)

## Acceptance Criteria Quality

- [ ] CHK009 - Does the plant requirement name the fault it reintroduces and the test that must go red? [Measurability, Spec §FR-007, §SC-002] (judge 2026-12-26: not met, §FR-007 says ac01, ac02 and ac03 must all fail under the words plant, but a words comparison still gives "changed" for both AC-2 pairs and stored reports are never recomputed, so ac02/ac03 would stay green; §SC-002 names only AC-1, so which test must go red is inconsistent)
- [x] CHK010 - Do the success criteria count every pair of AC-1 and AC-2 (6 of 6) with no pair missing? [Coverage, Spec §SC-001] (judge 2026-12-26: met, §SC-001: 4 AC-1 pairs kept and 2 AC-2 pairs changed, 6 of 6, matching §Input)

## Notes

- `/speckit-implement` reads this checklist's state but never changes its markers.
