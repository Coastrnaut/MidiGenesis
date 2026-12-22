# Review Checklist: MG-1370 refusal stops the plan without repair

**Purpose**: Requirements quality for refusal handling, the no-silent-fallback rule and replay before tasks.
**Created**: 2026-12-22
**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Completeness and Clarity

- [ ] CHK001 Is "refusal" defined, covering every shape the adapters can return (answered with a refusal stop, failed with the refusal kind, content_filter)? [Clarity, Spec FR-001, Edge Cases]
- [ ] CHK002 Are all plan-request adapters named in scope? [Completeness, Spec FR-001]
- [ ] CHK003 Is the result code and the person-facing message stated? [Clarity, Spec FR-002, FR-004, Clarifications]
- [ ] CHK004 Is the planner on the Claude studio route (the structured planner) in scope or stated out? [Completeness, Gap]

## Consistency

- [ ] CHK005 Is "only on a refusal" consistent with the bounded repair kept for non-refusal replies? [Consistency, Spec FR-003, US1 scenario 3]
- [ ] CHK006 Is the no-offline-plan rule after a refusal consistent with the announced-fallback rule for other failures, and is the owner ruling flagged? [Consistency, Spec FR-004, Clarifications Q1]
- [ ] CHK007 Is the relation to MG-2570 (no resend after a failure) stated? [Consistency, Spec US1 scenario 2]

## Coverage, Replay and Safety

- [ ] CHK008 Are the existing paths that already stop listed, each with its guarding test? [Coverage, Spec "What already exists", US2]
- [ ] CHK009 Is replay of stored songs covered (no stored field)? [Replay, Spec FR-005, Edge Cases]
- [ ] CHK010 Are tests limited to scripted providers with no spend? [Safety, Spec FR-006]
- [ ] CHK011 Is the fail mode given a planted case with a measurable result? [Acceptance, Spec US1 scenario 4, SC-003]
