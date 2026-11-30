# Transaction Requirements Quality Checklist: MG-159 MGL patches

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are inputs, effects on plan and effects on score specified for each of the four operations? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is the revision fingerprint defined precisely enough to be recomputed independently? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the contents of a receipt (revisions, diff, undo) fully specified? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the JSON form fully specified (fields, types, limits, error codes)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "replace the unlocked notes starting inside the region" unambiguous for notes crossing region boundaries? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the behaviour of later operations seeing earlier results stated? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the clamping vs refusal rule for transpose and velocity stated explicitly? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Are lock rules consistent with MG-152 (harmony), MG-155 (patch directives) and MG-157 (recompile)? [Consistency, Spec §FR-004]
- [x] CHK009 - Is regeneration consistent with the compiler's seeding and cell definition? [Consistency, Plan §Design Notes]

## Acceptance Criteria Quality

- [x] CHK010 - Can "byte-identical after failure" be measured (which serialization)? [Measurability, Spec §SC-002]
- [x] CHK011 - Are hand-computed expectations required for every operation kind? [Measurability, Spec §SC-001]

## Scenario & Edge Case Coverage

- [x] CHK012 - Are stale-revision scenarios defined for both apply and undo? [Coverage, Spec §SC-003]
- [x] CHK013 - Are all lock kinds crossed with all operation kinds addressed? [Coverage, Spec §SC-004]
- [x] CHK014 - Are empty patches, unknown names and bars inside repeat groups addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Security & Dependencies

- [x] CHK015 - Is the no-I/O/offline constraint stated, with input size and operation count limits? [Security, Spec §FR-007]
- [x] CHK016 - Is a performance bound stated for a typical transaction? [Gap, Plan §Performance Goals]
- [x] CHK017 - Is the dependency on the MG-157 compiler and its determinism documented? [Dependency, Spec §Assumptions]

## Evidence & Regression

- [x] CHK018 - Is preservation of historical fixtures and gates required explicitly? [Regression, Spec §FR-008]
- [x] CHK019 - Is the evidence to store per build configuration specified? [Traceability, Spec §SC-006]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
