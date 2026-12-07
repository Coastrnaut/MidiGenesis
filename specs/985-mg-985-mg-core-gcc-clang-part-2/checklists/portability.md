# Portability and Note Identity Requirements Checklist: MG-985

**Purpose**: Validate the quality of the part 2 portability and cross-platform note identity requirements before implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Is the part 2 file set defined by directory and file type with no ambiguity about headers? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the scan rules for part 2 defined by reference to one rule set rather than restated with possible drift? [Completeness, Spec §FR-002, §FR-004]
- [ ] CHK003 Is the empty allowlist stated together with its reason (the platform seam moved the one site)? [Completeness, Spec §FR-003, §US1]
- [ ] CHK004 Is the note identity grid fully enumerated (songs, seeds, arms, cell count, hash count)? [Completeness, Spec §FR-007]
- [ ] CHK005 Are both hash kinds defined in terms of the scored-notes rule, including ordering? [Completeness, Spec §Assumptions]
- [ ] CHK006 Is the pin provenance (platform, build type, revision relative to part 1 and part 2 edits) specified? [Completeness, Spec §FR-008, §Clarifications]
- [ ] CHK007 Is the pin registration (manifest, class) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK008 Is the planted change specified exactly (cell, note, direction of change, expected outcome per hash kind)? [Clarity, Spec §FR-009]
- [ ] CHK009 Is "no tolerance" for notes stated as exact equality of hashes? [Clarity, Spec §FR-008]
- [ ] CHK010 Is the content of a mismatch report specified (cell, kind, computed, pinned)? [Clarity, Spec §FR-010]
- [ ] CHK011 Is it clear that the engine family is fixed and not an arm? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK012 Are library_unspecified handling in the Edge Cases and the mismatch rule in FR-010 consistent (test fails; classification by the fix feature)? [Consistency, Spec §FR-010, §Edge Cases]
- [ ] CHK013 Do SC-003 counts (20 cells, 40 pins) match FR-007 and US3? [Consistency]
- [ ] CHK014 Is the self-test count in SC-002 consistent with MG-984's planted cases? [Consistency, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are requirements defined for part 2 files added by later merges (rerun after final merge)? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is a merged feature changing a Windows cell addressed without changing pins? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is a song that fails to parse or compile defined as a failure, not a skip? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 Is the missing-fixture case covered (exit code, not a pass)? [Edge Case, Contract]

## Non-Functional, Dependencies and Honesty

- [ ] CHK019 Is Windows byte-identity defined with measurable evidence (both pin sets plus full ctest)? [Measurability, Spec §FR-011]
- [ ] CHK020 Is the include-only diff constraint measurable? [Measurability, Spec §SC-004]
- [ ] CHK021 Are the Linux build, warnings and Linux note identity stated as unverified until MG-993, with zero claims? [Honesty, Spec §FR-012, §SC-005]
- [ ] CHK022 Are predecessor dependencies (MG-984, G4, G5b, G7b) and their effect on the scan and pins documented? [Dependency, Spec §Input]
- [ ] CHK023 Is the input restriction (dev fixtures only, no holdout) stated? [Assumption, Spec §Assumptions]
- [ ] CHK024 Is the Qt-free requirement for both tests stated? [Constraint, Spec §FR-006, §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
