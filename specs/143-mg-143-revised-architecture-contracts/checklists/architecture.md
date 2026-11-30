# Architecture Requirements Quality Checklist: MG-143 Revised architecture contracts

**Purpose**: Unit-test the requirements for layer completeness, rule precision, ADR traceability and future-module handling
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. `/speckit-implement` reads these markers but does not change them.

## Layer completeness

- [x] CHK001 Does the spec name every round-1 and round-2 module and assign each to exactly one layer? [Completeness, Spec §FR-001]
- [x] CHK002 Are the allowed (not only forbidden) dependency directions stated for each layer? [Gap, Spec §FR-001]

## Rule precision

- [x] CHK003 Are the forbidden headers enumerated precisely enough to be matched mechanically? [Clarity, Spec §Clarifications, FR-002]
- [x] CHK004 Is it specified whether link rules apply transitively (for example CLI → GUI library → Qt)? [Clarity, Gap, Spec §FR-003]
- [x] CHK005 Is it specified how commented-out or string-literal includes are treated? [Edge Case, Spec §Edge Cases]

## ADR traceability

- [x] CHK006 Are the required sections and the accepted-status rule for decision records defined? [Completeness, Spec §FR-006, Clarifications]
- [x] CHK007 Is the bidirectional link between rules and decision records required (every rule cites an ADR; every ADR lists its rules)? [Consistency, Spec §FR-006, SC-003]

## Future modules

- [x] CHK008 Is the behaviour for rules whose layer or target does not exist yet defined? [Edge Case, Spec §Edge Cases]
- [x] CHK009 Are the names of planned modules (MGL, orchestration, tool service) fixed so later features match the rules? [Assumption, Spec §Assumptions]

## Measurability

- [x] CHK010 Are the seeded violation cases enumerated so SC-002 can be measured? [Measurability, Spec §SC-002]
- [x] CHK011 Is running in every build configuration, including the Qt-free core build, a stated requirement? [Coverage, Spec §FR-005, SC-004]

## Notes

- Reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): CHK002 and CHK004 were gaps; spec amended (FR-008 allowed directions, FR-003 transitive link rules). All 11 items satisfied.
