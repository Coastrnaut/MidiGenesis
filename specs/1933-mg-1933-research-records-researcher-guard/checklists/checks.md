# Checks Checklist: drift markers and technical-report keys

**Purpose**: Requirements quality of MG-1933 (drift assertions, report keys, read-only, retired tests, equivalence)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement written well enough; it does not mean the code is done.

## Drift assertions

- [ ] CHK001 Is "markers present and matching" defined with measurable outcomes (outcome, coverage ratio, warnings)? [Clarity, Spec §FR-002]
- [ ] CHK002 Are both planted faults (a marked number, a marked table cell) specified with their expected outcome? [Coverage, Spec §FR-003, §FR-004a]
- [ ] CHK003 Is the behaviour for the real manuscript defined for both cases, no marker and markers present? [Completeness, Spec §FR-004]
- [ ] CHK004 Is the reason real markers are not judged stated, so the choice is honest rather than a gap? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is it stated which tables the planted copy is compared against? [Completeness, Plan §Design]

## Report keys

- [ ] CHK006 Is the optional nature of the technical report specified, including its absence? [Edge Case, Spec §FR-005, §FR-008]
- [ ] CHK007 Is the new field's presence rule (only when the id occurs in the report) unambiguous? [Clarity, Spec §FR-006]
- [ ] CHK008 Is the id-in-both-files case defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Are the two planted report ids and their expected statuses named? [Measurability, Spec §FR-007]

## Read-only and retired tests

- [ ] CHK010 Is "no research file is edited" stated for both code and tests? [Completeness, Spec §FR-001]
- [ ] CHK011 Is the relation to the retired r6 drift program and the gated MG-973 map stated (not revived, not edited)? [Consistency, Spec §Clarifications, §Assumptions]

## Equivalence unchanged

- [ ] CHK012 Is byte-identical output without a report required and tied to the existing tests? [Consistency, Spec §FR-008, §SC-003]
