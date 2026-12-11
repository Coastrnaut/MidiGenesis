# Traceability Checklist: Test-to-requirement mapping file and JUnit adapter

**Purpose**: Unit tests for the requirements of the mapping file and the read-only result adapter
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the location, first line and every column of the mapping file stated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Are all parts of the stable test key defined, including what goes in place of a missing assertion id? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all adapter findings listed (unknown key, unknown id, duplicate line, duplicate result, mismatch, refused file)? [Completeness, Spec §FR-005, FR-007]
- [x] CHK004 - Are all statuses a mapped test can show listed? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the run record's content (revision, configuration, tool version, shard, attempt, exit status, digest) stated? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [x] CHK006 - Is "stale" defined by a rule that gives one answer for any run and commit? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "safe reading" made concrete with a size limit and the refused declarations? [Clarity, Spec §FR-007]
- [x] CHK008 - Is it stated when the mapping file's version number goes up? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "mismatch" defined by which fields are compared against which source? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 - Is "unmapped test" (the drafted acceptance) the same thing as "unknown test key" everywhere? [Consistency, Spec §US1, FR-005]
- [x] CHK011 - Are the result download step and MG-1172's "only fetch downloads" rule consistent? [Consistency, Spec §FR-003]
- [x] CHK012 - Is the input folder for results on the MG-1173 input allowlist? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK013 - Is each planted fixture tied to the one finding or status it must produce? [Measurability, Spec §FR-009, SC-001]
- [x] CHK014 - Can SC-004 (originals unchanged) be measured with a stated method? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are renamed tests, multi-configuration tests and duplicate shard results addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the behaviour defined when no run is named or the run has no artifacts? [Coverage, Spec §Edge Cases]

## Privacy, Separation and Dependencies

- [x] CHK017 - Is the rule that no CTest registration, label, property, CMake file or test source changes stated as a requirement and a success criterion? [Coverage, Spec §FR-002, SC-003]
- [x] CHK018 - Are absolute paths and captured output removed from anything shown, and is the ledger never written? [Coverage, Spec §FR-007, FR-010]
- [x] CHK019 - Are the dependencies on MG-1171, MG-1173 and RP-228 stated, with the pilot's pass or fail effect on the lock? [Dependency, Spec §FR-008, Assumptions]

## Notes

- Review is a separate step after generation; `/speckit-implement` reads these markers but does not change them.
