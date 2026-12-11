# Cleanup Requirements Checklist: CMake, presets and CI without rounds

**Purpose**: Unit tests for the requirements of MG-1192 (kind rules, id handling, name map dependency, schema compatibility, unchanged behaviour, CI, ratchet)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Is a rule given for every one of the five match kinds? [Completeness, Spec §FR-001..FR-005]
- [x] CHK002 - Are the readers and writers of the schema string named, so the scope of FR-003 is bounded? [Gap, Spec §FR-003]
- [x] CHK003 - Is the refusal behaviour for an unknown schema value specified? [Gap, Exception Flow, Spec §FR-003]
- [x] CHK004 - Is the source of a "ledger-recorded MG id" for added ids named? [Clarity, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "each ctest regex selects the same test list" stated with the comparison method (before/after selected names under the map)? [Measurability, Spec §FR-002, Edge Cases]
- [x] CHK006 - Is the other-meaning phrase file named by its shared-folder path? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "fix round F1" classified consistently (kind 1 rewording vs kind 5 other meaning)? [Ambiguity, Input kinds list, Clarifications]

## Requirement Consistency

- [x] CHK008 - Do FR-008 and SC-001 (ratchet 0, 0 live) agree with the Assumption that kind 2/3 lines wait for MG-1165? [Conflict, Spec §FR-008, §SC-001, Assumptions]
- [x] CHK009 - Does the Assumption "ships kinds 1, 3 (aliases), 4 and 5" agree with FR-002 (kind 3 changes only by MG-1165's map)? [Conflict, Assumptions, Spec §FR-002]
- [x] CHK010 - Is "build outputs are byte-identical" consistent with the schema string change, given which files are build outputs? [Consistency, Assumptions, Spec §FR-006]
- [x] CHK011 - Is the kept old schema string's own round marker covered by an allow-list row with a reason from MG-1184's list? [Consistency, Spec §FR-003, §FR-004]

## Acceptance Criteria Quality

- [x] CHK012 - Is SC-003 tied to named CI workflows and the commit they run on? [Measurability, Spec §SC-003, §FR-007]
- [x] CHK013 - Is SC-004's planted old-string file named with where it lives? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are serial lists and known-failure lists (for example .github/macos/known-test-failures-core.txt) covered by the same name-map rule as regexes? [Coverage, Spec §FR-002]
- [x] CHK015 - Is the case where the schema reader lives in a folder moved by MG-1188 covered? [Edge Case, Dependency]

## Dependencies and Assumptions

- [x] CHK016 - Are MG-1184, MG-1185 and MG-1165 named with what each provides? [Dependency, Input]
- [x] CHK017 - Is the "MG-1164" predecessor's role stated? [Assumption, Input]
