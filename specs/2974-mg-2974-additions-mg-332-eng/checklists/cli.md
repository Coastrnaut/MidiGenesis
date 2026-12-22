# CLI Contract Requirements Quality Checklist: offline workspace chain (MG-2974)

**Purpose**: Unit tests for the requirements of the end-to-end workspace command line proof
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Is every verb of the chain listed, with the JSON output required for each? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the required JSON fields of each step named somewhere the test can follow? [Completeness, Plan data-model]
- [x] CHK003 - Is the expected exit code stated for every step and every planted misuse? [Completeness, Spec §FR-002, §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "offline" stated as a measurable condition (provider calls 0, no network or person)? [Clarity, Spec §FR-004]
- [x] CHK005 - Is "main unchanged" defined by a comparable value (the main head) and the points it is compared at? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the small compose request (form, seed, rounds) fixed so the chain is repeatable? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the "no new verb or field" rule consistent with the stated handling of a defect the chain finds? [Consistency, Spec §FR-007]
- [x] CHK008 - Is the promote scope (preview only) consistent between the stories, clarifications and data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 - Are the success criteria countable (11 steps, 2 refusals, 0 differing bytes, 0 provider calls)? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are refusals required to write nothing, and is that observable (empty folder, unchanged head)? [Coverage, Spec §US2]
- [x] CHK011 - Is the case of a step printing something other than one JSON object covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is determinism of the export (two exports, equal bytes) required? [Coverage, Spec §FR-005]

## Dependencies and Boundaries

- [x] CHK013 - Are the existing features the chain depends on named (MG-1631, MG-834, MG-654, MG-830)? [Dependency, Spec §Assumptions]
- [x] CHK014 - Is the studio command family excluded explicitly? [Scope, Spec §Assumptions]

## Notes

- Reviewed after generation, before analyze.
