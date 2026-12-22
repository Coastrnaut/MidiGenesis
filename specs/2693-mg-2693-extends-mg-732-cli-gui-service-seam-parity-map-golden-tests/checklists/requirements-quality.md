# Requirement Quality Checklist: MG-2693 census and planted parity

**Purpose**: Unit tests for the requirements writing of MG-2693
**Created**: 2026-12-22

`[x]` means the reviewer found the requirement-quality criterion satisfied; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all sources of each joined set named (commands: registry, map, catalog, reference; IA: compiled, file, map, audit)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Are the four MG-732 test names listed verbatim and the "registered exactly once" rule stated? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is a planted fault named for each of the three checks (ac01, ac02, ac03)? [Completeness, Spec §FR-006, Gap]
- [ ] CHK004 - Is the out-of-scope resume part (AC-4) stated? [Completeness, Spec §Input, §Assumptions]

## Requirement Clarity

- [ ] CHK005 - Is it defined how command names are read from each generated reference? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "independent" defined for the joined count? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is the planted per-command input change exactly specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Do the contract output lines and the success criteria agree on what passing prints? [Consistency, Contract, Spec §SC-001]
- [ ] CHK009 - Is the quickstart's planted procedure consistent with the requirement that nothing committed changes? [Consistency, Quickstart, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are missing-in-one-source, stale file, non-seam dry-run case and duplicate test name cases addressed? [Coverage, Spec §Edge Cases]

## Non-Functional

- [ ] CHK011 - Is it stated that the checks are offline and never claim support (verification by construction)? [Constraint, Plan §Constitution, Spec §FR-007]
- [ ] CHK012 - Is it stated that the default golden path is unchanged by the plant (offset 0)? [Constraint, Plan §Technical Context]

## Acceptance Criteria Quality

- [ ] CHK013 - Are the pass conditions measurable (0 differences, 3 of 3 plants caught, 0 files changed)? [Measurability, Spec §SC-002, §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
