# Requirements Quality Checklist: MG-914 mg_evidence freeze

**Purpose**: Unit tests for the freeze port requirements
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met.

## Equivalence

- [ ] CHK001 - Are messages, exit codes and written file bytes all named as equality targets? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK002 - Is the text-mode vs JSON-mode output of both commands defined? [Clarity, Spec §Clarifications, contracts/freeze-cli.md]
- [ ] CHK003 - Are the entry-parser rules enumerated (sections, Index rows, fields, defaults)? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are known differences from freeze.py (default root, error-dialog side effect, walk order of unsorted in-memory results) listed? [Gap, Spec §Assumptions]

## Add-only integrity

- [ ] CHK005 - Is "recorded values never change" stated for entries, rules hash and registry rows/memberships? [Completeness, Spec §FR-004, US2]
- [ ] CHK006 - Is the no-write-on-refusal rule stated for every refusal? [Clarity, Spec §FR-005, §SC-003]
- [ ] CHK007 - Is the behaviour with frozen.json absent defined? [Edge Case, Spec §Edge Cases]

## Row O1 planted cases

- [ ] CHK008 - Are the four O1 planted cases (changed byte, underpowered, bad family, new entry add-only) each tied to a scenario? [Coverage, Spec §US1, §US2]
- [ ] CHK009 - Are all family refusal variants and the margin rule listed? [Completeness, Spec §US2 scenario 4]
- [ ] CHK010 - Are allowed inputs restricted to repository files read-only, copies, S and P inputs? [Consistency, Spec §FR-009]

## Registry rules

- [ ] CHK011 - Is the deviation-entry acceptance (last deviation `new` hash) specified for check and write? [Clarity, Spec §Edge Cases, US2 scenario 6]
- [ ] CHK012 - Is the registry content (families, rows) defined as an entity? [Completeness, Spec §Key Entities]

## Result p rules

- [ ] CHK013 - Is the `catalog:<command>` exemption specified with an example? [Clarity, Spec §US3]
- [ ] CHK014 - Are the four result p problems enumerated? [Completeness, Spec §US3]

## Testability and dependencies

- [ ] CHK015 - Are both CTest names and what each needs (Python or not) stated? [Measurability, Spec §FR-010, §SC-004, Clarifications]
- [ ] CHK016 - Is the MG-903 dependency and its effect on implementation timing stated? [Dependency, Spec §Assumptions]
- [ ] CHK017 - Are schema file and output fields named? [Completeness, Spec §FR-007]
- [ ] CHK018 - Is the "no Qt, no network, no process" constraint stated? [Completeness, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
