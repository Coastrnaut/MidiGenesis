# Wording Requirements Quality Checklist: Plain identifiers in include/ and the Qt-free core

**Purpose**: Check that the MG-1189 requirements are complete, clear and testable before tasks and implementation
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer found the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the area listed folder by folder, so a file is in or out without judgement? [Completeness, Spec FR-001]
- [x] CHK002 - Is every kind of match (identifier, comment, string literal, path, test name, other meaning) given a stated treatment? [Completeness, Spec FR-002..FR-005]
- [x] CHK003 - Is the place where kept lines are listed named, with its columns? [Completeness, Spec Key Entities, Plan R5]
- [x] CHK004 - Is the migration rule for a renamed persisted key specified (what reads the old key, which test proves it)? [Completeness, Spec FR-004]
- [x] CHK005 - Are the evidence files named and their capture time stated? [Completeness, Gap]

## Requirement Clarity

- [x] CHK006 - Is "carries a round word only as history" defined by example and by a rule a reviewer can apply? [Clarity, Spec FR-003, contract]
- [x] CHK007 - Is "persisted or compared with recorded bytes" defined with a list of kinds? [Clarity, Spec FR-004]
- [x] CHK008 - Is "other-meaning use" defined and is the list it goes into named? [Clarity, Spec Edge Cases, FR-005]
- [x] CHK009 - Is the round word list referenced to a single source rather than restated? [Clarity, Spec FR-002]

## Requirement Consistency

- [x] CHK010 - Do User Story 1 (identifiers renamed) and research R1 (no identifier to rename) agree on what work remains? [Consistency]
- [x] CHK011 - Is the FR numbering in order and does every FR have a single statement? [Consistency, Spec FR-010]
- [x] CHK012 - Do the Qt-free rule (FR-007) and the constitution principle cited in the plan match? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 be measured with a named command and a named expected value? [Measurability, Spec SC-001]
- [x] CHK014 - Is "old project files still load" tied to named tests? [Measurability, Spec FR-008, SC-003]
- [x] CHK015 - Is the test-list comparison defined (preset, sorted names)? [Measurability, Spec FR-006]

## Edge Case Coverage

- [x] CHK016 - Is a header identifier used outside the area addressed? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Is a comment holding both a test name and a history tag addressed? [Edge Case, Gap]

## Dependencies and Assumptions

- [x] CHK018 - Are MG-1165 and MG-1195 named as the owners of the lines this feature leaves? [Dependency, Spec FR-005]
- [x] CHK019 - Is the order with MG-1190 stated? [Dependency, Spec Clarifications]

## Notes

- `/speckit-implement` reads this state but does not change markers.
