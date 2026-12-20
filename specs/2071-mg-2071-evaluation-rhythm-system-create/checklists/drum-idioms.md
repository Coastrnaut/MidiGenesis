# Drum Idioms Requirements Checklist: MG-2071

**Purpose**: Unit tests for the requirements of the trap and lo-fi drum idiom steps
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact roll content (instrument, count per beat, grid, velocity shape) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "section change" defined, including whether the song end counts as one? [Completeness, Spec §Key Entities, §US1-2]
- [x] CHK003 - Is the late-snare amount stated as a number tied to the beat length? [Clarity, Spec §FR-003, §Assumptions]
- [x] CHK004 - Is the version note specified by key, value and the presets it applies to? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the set of artifacts that must be re-recorded (bands, preset hashes) named with their writers? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "swung pair" defined well enough to compute the ratio from onsets? [Clarity, Spec §Key Entities]
- [x] CHK007 - Is the part on which the swing ratio is measured stated, with the reason? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "hi-hat onset" scoped (closed and pedal vs open hats) consistently between spec and contract? [Consistency, contracts/drum-idioms.md]

## Requirement Consistency

- [x] CHK009 - Do FR-005 (others byte-identical) and SC-004 name the same check scope? [Consistency, Spec §FR-005, §SC-004]
- [x] CHK010 - Does the default-on decision agree between Assumptions, Clarifications and FR-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are the seeds and request used by each success criterion stated? [Measurability, Spec §SC-001..003]
- [x] CHK012 - Is each AC tied to one named test? [Traceability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are sections without hi-hats or without drums covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the interaction with the closing drum fill in the roll beat specified? [Coverage, Spec §Clarifications]
- [x] CHK015 - Are non-4/4 and compound bars covered for both steps? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the interaction with shared-section copies (a section repeating an earlier one) addressed so no roll lands before the song end? [Coverage, Gap]

## Non-Functional

- [x] CHK017 - Is determinism (same seed, same bytes) required for the new steps? [Gap]
- [x] CHK018 - Is the Qt-free core constraint respected by where the steps live? [Constitution, plan.md]

## Dependencies & Assumptions

- [x] CHK019 - Is the dependency on the existing swing template value (0.25 swing_16th) stated as an assumption to pin? [Assumption, Spec §FR-002]
- [x] CHK020 - Is the relation to MG-2073 (drums follow bass, opt-in) stated so the two steps do not conflict? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
