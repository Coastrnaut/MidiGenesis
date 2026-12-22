# CLI Contract Requirements Checklist: MG-2673

**Purpose**: Requirements quality of the `studio album arc --suggest-order` contract, determinism and byte-identity
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all fields of `result.suggestion` named with their types and rules? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 Is the behaviour with `--suggest-order` and no `--order-profile` specified? [Completeness, Spec §FR-004]
- [ ] CHK003 Is the behaviour for an unknown profile with `--suggest-order` specified (code and exit)? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Is the catalogue (help) documentation of the new parameter and output field required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "best-scoring order" defined precisely for both the exhaustive and the sampled methods? [Clarity, Spec §FR-002]
- [ ] CHK006 Is the tie rule stated so that exactly one order is chosen? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is "advisory" defined by an observable property (`applied` false, album unchanged)? [Clarity, Spec §FR-001, §FR-005]

## Requirement Consistency

- [ ] CHK008 Is `suggestion.score` required to equal `result.arc.best_score` in every case, including sampled? [Consistency, Spec §FR-001, §Clarifications]
- [ ] CHK009 Do the byte-identity rule (FR-003) and the new field (FR-001) not conflict (field only with the flag)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Are the expected values for `falling6` under `rise-v1` stated as numbers (score 0 vs 5, rising order)? [Measurability, Spec §SC-001]
- [ ] CHK011 Is the clean rerun's comparison scope named (which parts are compared byte for byte)? [Measurability, Spec §FR-008, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are empty, one-track and already-best albums addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is the sampled case where the album order beats every sampled order addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [ ] CHK014 Are offline, no-provider and no-spend constraints stated? [Non-Functional, Spec §FR-009]
- [ ] CHK015 Is the unchanged order-profile catalogue and frozen hash stated? [Constraint, Spec §FR-007]
- [ ] CHK016 Are the out-of-scope AC-1 parts named as a proposed split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state and does not change the markers.
