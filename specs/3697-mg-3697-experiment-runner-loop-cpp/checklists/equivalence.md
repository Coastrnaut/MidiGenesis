# Equivalence Requirements Checklist: MG-3697 runner loop

**Purpose**: Unit tests for the requirements on byte identity, ordering, stop reasons, test-double compatibility and scope
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged that the requirement-quality criterion is met. It does not mean the work is
implemented.

## Requirement Completeness

- [x] CHK001 - Does the spec list every workspace file the run writes, including those written by the Python helpers it calls? [Completeness, Spec §FR-004]
- [x] CHK002 - Are the row reason strings (not only the run's stop reasons) required to stay word for word? [Gap, Spec §FR-005]
- [x] CHK003 - Are the scripted cases complete for every dispatch decision: pressure unknown, two workers, a remote run, and a rerun in a workspace with an old cancel file? [Coverage, Spec §FR-006]
- [x] CHK004 - Is every name imported or patched by the tests, arm.py and morph_stdio.py listed or covered by a rule? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the work that stays in Python listed with its reason and the slice that takes it? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Are the fields allowed to differ in the dev run listed by name, with no open-ended wording? [Clarity, Spec §FR-007]
- [x] CHK007 - Is "byte-identical" defined for both the files (canonical) and the returned report and stdout (insertion order)? [Clarity, Spec §FR-006, Plan R2]
- [x] CHK008 - Is the split between decisions and work stated precisely enough to place each piece of the old loop? [Clarity, Spec "Why the loop is split"]
- [x] CHK009 - Is the rule for mapping worker exceptions to stops stated exactly (types, substrings, truncation length)? [Clarity, Spec Edge Cases, Research R5]

## Requirement Consistency

- [x] CHK010 - Do the spec's "Kept in Python" table, FR-010 and the plan's structure agree on what moves? [Consistency]
- [x] CHK011 - Does the ledger's "studio command" wording agree with the review-serve choice, with the difference recorded? [Consistency, Spec Clarifications]
- [x] CHK012 - Are the contract, the data model and research R2 consistent on who owns dict order and how sub-objects are copied? [Consistency]
- [x] CHK013 - Are SC-003 and FR-003 consistent about which tests must pass unedited? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 - Are SC-001 to SC-005 each measurable without knowing the implementation details? [Measurability]
- [x] CHK015 - Is the base revision of the recorded fixture required to be named? [Traceability, Spec §FR-006]
- [x] CHK016 - Is it required that the dev-run digests are recorded where a reviewer can find them? [Traceability, Spec Clarifications]

## Edge Cases and Failure Handling

- [x] CHK017 - Is the server-missing or server-stopped behaviour defined, with no fallback? [Edge Case, Spec Edge Cases]
- [x] CHK018 - Is the order of errors before and during the prologue defined so the first failing check is unchanged? [Edge Case, Research R7]
- [x] CHK019 - Are cancel and capacity behaviour mid-round and during verification both covered? [Coverage, Spec §FR-005, §FR-006]

## Non-Functional, Dependencies and Assumptions

- [x] CHK020 - Is the dependency on MG-3696 (rows ops, server wrapper) stated, with implement gated on it? [Dependency, Spec Assumptions]
- [x] CHK021 - Are offline and privacy constraints stated for the fixture and the engine (no clock, process, network or private data)? [Gap, Spec §FR-009]
- [x] CHK022 - Is the "no Music-lane number moves" guard stated as a list of named outputs? [Clarity, Spec §FR-008]
- [x] CHK023 - Is the performance cost of the step protocol bounded in the plan? [Non-Functional, Plan Technical Context]

## Notes

- `/speckit-implement` reads this checklist but does not change it.
