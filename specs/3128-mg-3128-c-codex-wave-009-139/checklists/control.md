# Control Checklist: A modest control change with the same seed changes the intended track

**Purpose**: requirement quality of the same-seed control change (reviewed by the feature agent before analyze)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

## Requirement Completeness

- [ ] CHK001 Is the expected direction stated for every control? [Completeness, Spec §US1, FR-001]
- [ ] CHK002 Is it stated what must stay the same on the other tracks? [Completeness, Spec §FR-002]

## Requirement Clarity and Consistency

- [ ] CHK003 Is "modest" given as sizes? [Clarity, Spec §Assumptions]
- [ ] CHK004 Is chance ruled out as the cause of a difference? [Consistency, Spec §FR-003, Edge Cases]

## Coverage and Measurability

- [ ] CHK005 Are tracks that follow another track addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK006 Is a control without effect defined as a failure? [Measurability, Spec §FR-005, SC-002, SC-003]
- [ ] CHK007 Is the border to AI requests stated? [Scope, Spec §Assumptions]
