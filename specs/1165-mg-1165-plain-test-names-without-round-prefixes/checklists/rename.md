# Test Rename Requirements Checklist: plain test names

**Purpose**: Unit tests for the requirements of MG-1165 (token rule, naming rule, map format, manifest resolution, protected set, live readers, planted cases)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [x] CHK001 - Is the round-token rule written as plain segment steps (which segments count) rather than only by reference to RP-233? [Clarity, Spec §FR-001]
- [x] CHK002 - Does FR-001 name the current home of the RP-233 terms (MG-1184's shared folder) so the rule has one source? [Clarity, Dependency]
- [x] CHK003 - Is "recorded gate manifest" given a location (tracked and `.autonomy/evidence`) for FR-006? [Clarity, Spec §FR-006]
- [x] CHK004 - Is FR-002's map row consistent with FR-012's four columns (the retiring feature id in `feature`)? [Consistency, Spec §FR-002, §FR-012]

## Requirement Completeness

- [x] CHK005 - Are the live places that name tests (CI workflows, known-failure lists, gate lists, presets, maintained docs) required to be updated in the same change? [Gap, Edge Cases]
- [x] CHK006 - Is the program that runs `governance.test_names_plain` and its exit codes specified? [Gap]
- [x] CHK007 - Is the baseline (name and label list before the rename) required as evidence with a named location? [Completeness, Spec §SC-005]
- [x] CHK008 - Is the build tree the check reads named? [Gap, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 - Do FR-004 and SC-005 agree on how retirements are counted? [Consistency]
- [x] CHK010 - Do FR-010's five planted cases match the negative test description? [Consistency, Spec §FR-010]
- [x] CHK011 - Is the scope boundary with MG-1185 (file wording) and MG-1186/1188 (file and folder names) stated? [Consistency, Assumptions, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is SC-004's protected set measured by hashes before and after with a named list? [Measurability, Spec §SC-004]
- [x] CHK013 - Is the manifest resolution result recorded with a named file? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are CMake helper-function identifiers with round tokens (not test names) placed in or out of scope? [Coverage, Gap]
- [x] CHK015 - Is the collision rule's qualifier source (audit row) and its failure mode stated? [Edge Case, Spec §FR-011]
- [x] CHK016 - Is the case of a name cited in ledger records but neither registered nor in the map covered (fails as unresolved)? [Edge Case, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK017 - Is a run-time bound stated for the check? [Gap, Non-Functional]
- [x] CHK018 - Is the no-regex readability rule stated for the check? [Gap]

## Dependencies and Assumptions

- [x] CHK019 - Are MG-1033, MG-1087, MG-1163 and MG-1164 named as predecessors with what each provides? [Dependency, Assumptions]
