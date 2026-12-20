# Shortlist Checklist: role-guarded, diverse lab shortlist

**Purpose**: Requirements-quality review of class definition, interleave, equal-values rule, dead zones, unchanged output and fixtures
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement quality criterion met; it does not mean the work is done.

## Clarity

- [ ] CHK001 Is the rule that tells a fill from a groove stated in checkable terms, with examples? [Clarity, Spec §Edge Cases, §Clarifications]
- [ ] CHK002 Is the condition under which rank classes apply consistent between the spec and the data model? [Consistency, Spec §FR-001, data-model.md]
- [ ] CHK003 Is the interleave order defined, including ties between classes? [Clarity, Spec §FR-002]
- [ ] CHK004 Are "values" and their equality (including unknown values) defined for the same-strategy rule? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK005 Is a dead zone defined by its grouping key and the reported range per parameter? [Clarity, Spec §User Story 3]

## Coverage and Measurability

- [ ] CHK006 Is byte-identical output required and bounded (which cycles must not change)? [Measurability, Spec §FR-005]
- [ ] CHK007 Is the handling of re-recorded fixtures, reviews and promoted presets stated? [Completeness, Spec §Clarifications]
- [ ] CHK008 Does each acceptance fail case have a planted report that must be refused? [Coverage, Spec §FR-006, §SC-004]
- [ ] CHK009 Are the success criteria tied to named committed cycles? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK010 Is it stated that no metric or CHART reading changes? [Constraint, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
