# Requirements Quality Checklist: MG-878 CLI paths (build review)

**Purpose**: Unit tests for the MG-878 requirements before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all write commands affected by the refusal named, with the two exempt commands stated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are the diagnostic codes and exit number of each refusal case specified? [Completeness, Spec §FR-001]
- [x] CHK003 Is the folder state after a refusal defined for missing, empty and unrelated-content folders? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK004 Are all four places that state the midi-export exit (code, docs, R6-061 table, pinned test) named? [Completeness, Spec §FR-003, §FR-004, SC-002]
- [x] CHK005 Is the migration note's text form and JSON form fully specified, including the no-version case? [Completeness, Spec §FR-005]
- [x] CHK006 Is the guide update named with its file? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 Is "source version" defined per source format (mgproj, midi, mgl, journal)? [Clarity, Spec Edge Cases, Plan data-model]
- [x] CHK008 Is "dropped items" counted the same way as the existing "not imported" lines? [Clarity, Spec §FR-005]
- [x] CHK009 Is the boundary between an I/O failure (3) and a parse failure (4) for midi-export stated? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 Do the Edge Cases agree with the Clarifications on which sources record a version? [Consistency]
- [x] CHK011 Do FR-001 and User Story 1 name the same set of commands? [Consistency]
- [x] CHK012 Does the contract's message text match the existing read-command refusals the Clarifications reuse? [Consistency, contracts/cli-paths.md]

## Acceptance Criteria Quality

- [x] CHK013 Does SC-004 name an anchored ctest line whose test count matches the tests the stories name? [Measurability, Spec §SC-004]
- [x] CHK014 Is every user story's independent test one of the SC-004 tests? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the "path exists and is a file" case covered? [Edge Case, Spec Edge Cases]
- [x] CHK016 Is a drop-reporting import (dropped > 0) covered as well as the nothing-dropped import? [Coverage, Spec US3 scenario 2]
- [x] CHK017 Is the regression case "a created workspace still composes" stated? [Coverage, Spec US1 scenario 3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 Are the offline/no-provider and Qt-free core constraints stated? [Constitution, Spec Assumptions, Plan]
- [x] CHK019 Is the evidence log location named? [Gap]
- [x] CHK020 Are the assumption about which "migration" is meant and its reversibility recorded? [Assumption, Spec Assumptions]
- [x] CHK021 Is a change note required for every changed exit code? [Completeness, Spec §FR-004]
