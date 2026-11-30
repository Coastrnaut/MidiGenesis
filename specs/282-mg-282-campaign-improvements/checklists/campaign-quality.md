# Staged Campaign Requirements Quality Checklist: MG-282 Campaign improvements

**Purpose**: Reviewer-owned "unit tests for the requirements" of staged campaigns (resume determinism, lineage, budgets, finalists, offline default, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [ ] CHK001 - Are all stages, their order, their inputs and their artifacts specified? [Completeness, Spec §FR-002, Data model]
- [ ] CHK002 - Are every budget field, its default and its valid range specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are all lineage entry fields and the chaining rule specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the finalist manifest contents and ordering rules specified, including ties and failed jobs? [Completeness, Spec §FR-008, §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "identical to the baseline" defined as a precise list of compared artifacts, and are allowed differences (session counts) named? [Clarity, Spec §Clarifications, §FR-006]
- [ ] CHK006 - Is the effect of the wall-clock budget on determinism stated unambiguously? [Clarity, Spec §FR-003, §Clarifications]
- [ ] CHK007 - Is it clear when the note cap is checked and what happens afterwards? [Clarity, Spec §Clarifications, §FR-007]

## Requirement Consistency

- [ ] CHK008 - Are the error codes consistent between the edge cases, acceptance scenarios and FR-009? [Consistency, Spec §FR-009]
- [ ] CHK009 - Is the "agent stage" term consistent with the offline-only critique stage across spec and plan? [Consistency, Spec §Clarifications, §FR-010]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the interruption patterns used to demonstrate determinism enumerated and reproducible? [Measurability, Spec §SC-001, §US1]
- [ ] CHK011 - Are tampering cases and their expected typed errors enumerated? [Measurability, Spec §SC-002, §US2]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are cancellation inside a stage, a foreign checkpoint, a missing campaign and a truncated checkpoint covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the refine stage behaviour without usable critique findings or with budget 0 specified? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the recovery path after a failed job (campaign continues, job excluded from finalists) specified? [Recovery, Spec §FR-007]

## Non-Functional, Honesty and Provenance

- [ ] CHK015 - Is the offline-only, network-free and Qt-free constraint stated, with no provider call in the critique stage? [Constraint, Spec §FR-010]
- [ ] CHK016 - Is the finalist ranking explicitly labelled as a metric score and not musical quality? [Honesty, Spec §US4, §Non-Goals]
- [ ] CHK017 - Are lock invariants preserved through the refine stage by reference to the MG-277/MG-281 guarantees? [Locks, Plan §Constitution Check]
- [ ] CHK018 - Is atomic writing of every artifact and checkpoint required? [Reliability, Spec §FR-002, §FR-004]

## Dependencies and Regression

- [ ] CHK019 - Is the MG-129 campaign format and behaviour required to stay unchanged? [Regression, Spec §Edge Cases, §FR-010]
- [ ] CHK020 - Are the determinism assumptions of evolution, critic-guided search and project round-trips documented? [Assumption, Spec §Assumptions]
- [ ] CHK021 - Is the evidence for native gates (red log, feature-check log) specified? [Traceability, Plan §Constitution Check]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
