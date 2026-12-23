# Review Checklist: MG-1370 refusal stops the plan without repair

**Purpose**: Requirements quality for refusal handling, the no-silent-fallback rule and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [x] CHK001 Is "refusal" defined, covering every shape the adapters can return (answered with a refusal stop, failed with the refusal kind, content_filter)? [Clarity, Spec FR-001, Edge Cases] - met by FR-001 and Edge Cases (refusal stop, failed refusal, content_filter, command-line refusal, empty text).
- [x] CHK002 Are all plan-request adapters named in scope? [Completeness, Spec FR-001] - met by FR-001 (the three adapters, named in plan Technical Context).
- [x] CHK003 Is the result code and the person-facing message stated? [Clarity, Spec FR-002, FR-004, Clarifications] - met by FR-002 (`plan.refused`) and Clarifications Q1 (message text).
- [x] CHK004 Is the planner on the Claude studio route (the structured planner) in scope or stated out? [Completeness, Gap] - was a gap; FR-004 and "What already exists" now name the structured planner on the Claude route.

## Consistency

- [x] CHK005 Is "only on a refusal" consistent with the bounded repair kept for non-refusal replies? [Consistency, Spec FR-003, US1 scenario 3] - met by FR-003 and US1 scenario 3.
- [x] CHK006 Is the no-offline-plan rule after a refusal consistent with the announced-fallback rule for other failures, and is the owner ruling flagged? [Consistency, Spec FR-004, Clarifications Q1] - met by FR-004 and Clarifications Q1 (owner ruling flagged).
- [x] CHK007 Is the relation to MG-2570 (no resend after a failure) stated? [Consistency, Spec US1 scenario 2] - met by US1 scenario 2 (MG-2570 already sends once; code becomes plan.refused).

## Coverage, Replay and Safety

- [x] CHK008 Are the existing paths that already stop listed, each with its guarding test? [Coverage, Spec "What already exists", US2] - met by "What already exists" and US2 (alias names in Clarifications Q2).
- [x] CHK009 Is replay of stored songs covered (no stored field)? [Replay, Spec FR-005, Edge Cases] - met by FR-005 and Edge Cases.
- [x] CHK010 Are tests limited to scripted providers with no spend? [Safety, Spec FR-006] - met by FR-006.
- [x] CHK011 Is the fail mode given a planted case with a measurable result? [Acceptance, Spec US1 scenario 4, SC-003] - met by US1 scenario 4 and SC-003 (2 calls fails).
