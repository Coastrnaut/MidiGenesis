# Release Requirements Quality Checklist: Release documentation build (wave 6)

**Purpose**: Unit tests for the requirements of MG-1182 (redaction and privacy, reproducibility, offline links, no
publication, docs-environment boundary)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (the lead at merge) found the requirement-writing criterion met; it does not
mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all three allowlist row kinds and their fields specified? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the starting list of blocked paths named, with the rule for adding and removing rows? [Completeness, Spec Clarifications]
- [x] CHK003 - Are the inputs the release build reads and the only place it writes named? [Completeness, Spec §FR-001, §FR-006]
- [x] CHK004 - Are the finding codes for each refusal listed? [Gap]
- [x] CHK005 - Is the accepted version form specified? [Completeness, Spec Edge Cases]

## Requirement Clarity

- [x] CHK006 - Is "passing final audit" defined by named files and fields? [Clarity, Spec §FR-007]
- [x] CHK007 - Is "reproducible" stated as byte-identical output, with any allowed differences named? [Clarity, Spec §FR-008]
- [x] CHK008 - Is "mentions a blocked path" defined as a plain text match on the page sources? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK009 - Are command, output paths and job names consistent with MG-1172 and MG-1173? [Consistency, Dependency]
- [x] CHK010 - Is the research rule consistent with steer 11.10 Q9 (originals in place, curated references, cleared summaries only)? [Consistency, Spec §FR-004]
- [x] CHK011 - Does every requirement keep documentation outside CMake, CTest, presets and gates? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Does SC-002 name each planted private-path case it counts? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the time budget stated with the machine and the size it applies to? [Measurability, Spec §FR-011]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is the case of an excluded page linked from an allowed page covered? [Coverage, Spec Edge Cases]
- [x] CHK015 - Is the handling of external links (listed, never followed) specified? [Coverage, Spec §FR-006]
- [x] CHK016 - Is a failed release build required to leave no partial output? [Coverage, Exception Flow, Spec §SC-002]

## Non-Functional Requirements

- [x] CHK017 - Are the no-network and no-write-outside-build-folder rules stated as requirements? [Non-Functional, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK018 - Are the start conditions and the MG-1172, MG-1173 and MG-1181 dependencies stated? [Assumption]
- [x] CHK019 - Is publication stated as a separate owner action with what must be recorded? [Dependency, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state and never changes markers.
