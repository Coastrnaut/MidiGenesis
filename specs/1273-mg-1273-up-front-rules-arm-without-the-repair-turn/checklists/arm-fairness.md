# Arm Fairness Checklist: Up-front rules arm without the repair turn

**Purpose**: Requirements-quality review of the two-arm comparison's fairness and offline boundary
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Clarity

- [ ] CHK001 - Is the rule text defined by its sources, order and marker so both arms can share it exactly? [Clarity, Spec §FR-001]
- [ ] CHK002 - Is where each arm carries the rule text stated (repair request vs first request, end of the last user turn)? [Clarity, Spec §FR-002, §FR-003, §Clarifications]
- [ ] CHK003 - Are the repair-turn limits of both arms stated as numbers? [Clarity, Spec §FR-002, §FR-003]

## Requirement Consistency

- [ ] CHK004 - Is the baseline (repair) arm's first request required to equal today's planner request? [Consistency, Spec §US1 s3]
- [ ] CHK005 - Is the accept test the same for both arms? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK006 - Is rule-text identity proven from the actual requests (read back), with a planted change that must be caught? [Measurability, Spec §US1 s1-s2, §SC-001]
- [ ] CHK007 - Are the send counts of each arm on a failing first reply specified? [Measurability, Spec §US2 s2, §SC-002]

## Non-Functional

- [ ] CHK008 - Is the non-mock refusal specified with its code and "0 sends", and is "no provider contact" a requirement? [Safety, Spec §FR-005, §FR-006]

## Scope

- [ ] CHK009 - Is the boundary stated that wiring into a studio command and the E29 step list is a later, amended step? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
