# Export Requirements Quality Checklist: batch AV packages and alignment refusal (MG-2973)

**Purpose**: Unit tests for the requirements of the batch audiovisual option and the tested alignment refusal
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are the package's folder name and its four files stated for a batch item that asks for it? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the batch's behaviour for a refused package (count, exit code, message content) specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the order of bundle and package, and the case of a refused bundle, specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "more than one sample off" stated with the exact boundary (1 passes, 2 refused)? [Clarity, Spec §FR-005]
- [x] CHK005 - Is the value that asks for a package unambiguous (only JSON true)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "leaves nothing" defined as an observable fact (no target, no staging folder, unchanged listing)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 - Are byte-identity requirements for items without the field consistent with FR-007's goldens rule? [Consistency, Spec §FR-002, §FR-007]
- [x] CHK008 - Is the test-only hook's default and its exclusion from every command consistent across spec and data model? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Are the success criteria countable (2 folders, 4 files, 0 differing bytes, 0 new entries)? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are planted failures after each written file covered, not only after the WAV? [Coverage, Spec §US2]
- [x] CHK011 - Are unsafe item names and empty songs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is a negative delay value addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Boundaries

- [x] CHK013 - Is the audio source limited to the built-in synthetic renderer with no SoundFont or download? [Constraint, Spec §Assumptions]
- [x] CHK014 - Is the studio command family's batch mode excluded explicitly? [Scope, Spec §Assumptions]

## Notes

- Reviewed after generation, before analyze.
