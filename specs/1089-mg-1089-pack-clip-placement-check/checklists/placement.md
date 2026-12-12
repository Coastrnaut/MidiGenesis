# Placement Requirements Quality Checklist: Pack and clip placement check

**Purpose**: Unit tests for the requirements of the pack placement check
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all five check names and their pass/fail/info states specified? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 - Are the stems.json fields the check reads listed with their exact names? [Completeness, Spec Key Entities]
- [x] CHK003 - Are the report additions over schema 2 (pack flag, item source) specified? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the exit-code contract (0, 1, 2) specified, including unreadable files and a non-pack report? [Completeness, Spec §FR-001, Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "pack origin" defined with a concrete position? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the mapping from a stem to its song-file track defined unambiguously? [Clarity, Clarifications, Spec §FR-002]
- [x] CHK007 - Is "trim" defined with a threshold and distinguished from a lengthened item? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK008 - Is the position tolerance stated (or referenced to MG-1088)? [Clarity, Spec Edge Cases]
- [x] CHK009 - Is the rule for duplicate and missing conductor markers specified per tempo and per meter change? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 - Do the spec's clarification on the program home and the plan's program name agree? [Consistency, Clarifications, plan.md]
- [x] CHK011 - Do the planted cases in the spec (FR-008), data model and contract count agree (5 planted + 1 trim)? [Consistency, Spec §FR-008, §SC-002]
- [x] CHK012 - Are the roles rules consistent between FR-006, the clarifications (song file, clip tracks) and the data model lines? [Consistency]
- [x] CHK013 - Is the check output order consistent between the plan and the contract? [Consistency, contracts/pack-check.md]

## Acceptance Criteria Quality

- [x] CHK014 - Is each success criterion measurable by a count or a state? [Measurability, Spec §SC-001..SC-004]
- [x] CHK015 - Does every planted case name the check expected to catch it? [Acceptance Criteria, data-model.md]

## Scenario and Edge Case Coverage

- [x] CHK016 - Is leading silence (a stem starting after the origin) covered by a requirement and the fixture? [Coverage, Spec §US1]
- [x] CHK017 - Is a nonzero clip start covered? [Coverage, Spec §US2]
- [x] CHK018 - Are excluded stems and empty clip tracks addressed? [Edge Case, Spec Edge Cases]
- [x] CHK019 - Is an item from an unknown source or the song file addressed? [Edge Case, Spec §FR-006]

## Non-Functional, Independence and Claims

- [x] CHK020 - Is reading MIDI only through the independent reader required? [Independence, Spec §FR-007]
- [x] CHK021 - Do requirements keep the host pack run "not run" and forbid host claims? [Claims, Spec §FR-009]
- [x] CHK022 - Are offline and no-evidence-access constraints stated? [Privacy, Spec §FR-010]
- [x] CHK023 - Is the run time bound stated? [Non-Functional, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK024 - Is the dependency on the MG-1088 report shape and on stems.json v3 (MG-1040) stated? [Dependency, Spec Input]
- [x] CHK025 - Is the producer of real pack reports (owner/operator step, MG-1090/MG-1091) stated as an assumption? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.

## Review (2026-12-10, before analyze)

All 25 items evaluated against spec, plan, data model and contract. Fixed before ticking:
- CHK004: FR-001 now states exit 1 for a non-pack report and for an unreadable or invalid input file.
- CHK009: FR-005 now also makes a marker at an undeclared position a difference (as the plan's "extra marker").
Result: 25/25 ticked.
