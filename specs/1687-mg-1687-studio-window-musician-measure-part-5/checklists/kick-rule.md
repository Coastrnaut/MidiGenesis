# Kick Rule Requirements Checklist: Kick detection from the declared kit

**Purpose**: Unit tests for the requirements of the kick rule and the v2 metric (declaration, fallback, v1 identity, CHART isolation)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is
built. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 - Is the order of the kick rule (kick-named track, declared keys, GM 35/36) stated in one place? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the format of the kick declaration (key name, separator, value range) defined? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is "drum track" defined the same way as in v1? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are the version 2 relationship check's inputs and the source of its kicks specified? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the content of the v2 explanation (which rule was used) required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "kick role" defined with a testable word rule? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is it clear whether declared keys add to or replace the GM 35/36 fallback? [Clarity, Spec §Edge Cases]
- [ ] CHK008 - Is the behaviour for an invalid declaration stated (ignored as a whole, explained)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 - Is the "every note of a kick-named track" rule consistent between FR-002, the clarifications and the data model? [Consistency]
- [ ] CHK010 - Do FR-004 (v2 equals v1 without a declaration) and FR-001 (same formula apart from the kick set) agree on confidence and unknown flags? [Consistency, Spec §FR-001, §FR-004]

## Acceptance Criteria Quality

- [ ] CHK011 - Is SC-001 measurable as exact equality with the key-36 twin? [Measurability, Spec §SC-001]
- [ ] CHK012 - Can SC-004 (no v1 value changes) be checked against named goldens? [Measurability, Spec §SC-004, §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are non-drum tracks named "kick" addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the "no kick under the v2 rule" case defined (unknown, with explanation)? [Edge Case, Spec §Edge Cases]

## Dependencies, Assumptions and Isolation

- [ ] CHK015 - Is it stated that the CHART, lock statistics, weight profiles and genre ranges do not read the v2 id? [Completeness, Spec §FR-007, §Clarifications]
- [ ] CHK016 - Is the assumption behind reading "declared drum map" as a song-level kick declaration recorded as a reversible decision? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is the golden impact (appended rows, Linux/macOS runtime pins) named in the plan? [Dependency, Plan §R4]

## Notes

- Items are reviewed against spec.md, plan.md, research.md, data-model.md and contracts/kick-rule.md.
