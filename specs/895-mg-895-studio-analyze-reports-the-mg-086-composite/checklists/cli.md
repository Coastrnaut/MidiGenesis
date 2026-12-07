# CLI Requirements Checklist: `studio analyze` reports the MG-086 composite scores

**Purpose**: Unit tests for the requirements of MG-895 (option contract, legacy equality, byte identity, refusals, catalog/docs, no-peek fixtures)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all fields of the composite block named, with which are always present and which are conditional? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the profile choice rule (explicit, project preset, default) stated with the source value for each branch? [Completeness, Spec §Clarifications, §FR-002]
- [x] CHK003 - Are both refusal cases (weights without composite, unknown profile) specified with exit code and diagnostic code? [Completeness, Spec §FR-004]
- [x] CHK004 - Are all documentation surfaces that must name the option listed (catalog, catalog page, CLI reference, parity map)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "equal to legacy" defined field by field, including how the default-profile note maps to legacy profileNote? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "byte-identical without the option" made measurable (which outputs, compared against what)? [Clarity, Spec §FR-005, §Clarifications]
- [x] CHK007 - Is the interpretation label given as exact text? [Clarity, Spec §FR-001]
- [x] CHK008 - Is "no second implementation" stated as a requirement on the shared profile rule, not only as intent? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 - Is the studio refusal of an unknown profile consistent with the decision to keep legacy behaviour (compositeError) unchanged? [Consistency, Spec §Clarifications]
- [x] CHK010 - Do the user stories, FRs and success criteria agree on the number of fixtures and fields compared? [Consistency, Spec §SC-001, §US1]
- [x] CHK011 - Is the interaction with `--seeds` and `--mgl` consistent with the existing command contract? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Does each success criterion carry a count (5 of 5 fields, 0 bytes, 2 of 2 refusals, 0 failures)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK013 - Is the named test tied to the stories it proves? [Traceability, Spec §US1-US2, §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are the all-unknown case and the preset-without-profile case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the case of both studio hosts (workspace and Qt-free core) covered? [Coverage, Spec §Clarifications]

## Non-Functional, Dependencies and Constraints

- [x] CHK016 - Is the no-peek fixture rule a requirement, with the fixtures named? [Constraint, Spec §FR-007, §Clarifications]
- [x] CHK017 - Are offline, read-only and Qt-free constraints stated? [Constraint, Spec §FR-008]
- [x] CHK018 - Is the overlap with MG-891 (same command on another branch) and its merge rule documented? [Dependency, Spec §Assumptions]
- [x] CHK019 - Is the MG-769 ordering stated? [Dependency, Spec §Assumptions]

## Notes

- Evaluated by the feature agent 2026-12-06: CHK006 was not met (whole-output byte identity is not measurable because the revision identity of an --input file differs per run); SC-002 and the fixture clarification now name the report pins and the excluded field. All 19 met after the fix.
