# Timing and Harmony Requirements Quality Checklist: Accompaniment that follows a played part

**Purpose**: Unit tests for the requirements of MG-1535 (timing, harmony, refusals, consistency, testability)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation progress.

## Requirement Completeness

- [x] CHK001 Are all timing elements that must be copied (tempo changes, meter changes, ticks per quarter, tempo-declared flag) listed? [Completeness, Spec §FR-002]
- [x] CHK002 Is the content of the accompaniment song (which tracks, which chords) fully stated? [Completeness, Spec §FR-001, §FR-008]
- [x] CHK003 Are the bass and chord registers given as numbers? [Completeness, Spec §FR-004]
- [x] CHK004 Is the reported information (spans, chord-tone share, first-bar tempo) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is "follows the played tempo" defined precisely (recorded tempo map, not estimation)? [Clarity, Spec §Assumptions]
- [x] CHK006 Is "follows the harmony" quantified (strong-beat chord-tone share threshold)? [Clarity, Spec §US2]
- [x] CHK007 Is the bar range covered by the accompaniment defined (first to last played note)? [Clarity, Spec §FR-003, §Edge Cases]

## Requirement Consistency

- [x] CHK008 Do the spec refusal codes match the contract's codes and order? [Consistency, Spec §FR-005, contracts/accompany.md]
- [x] CHK009 Do the spec's bass rule ("root on the chord's start, held for its span") and the contract agree? [Consistency, Spec §FR-004]
- [x] CHK010 Is the key rule consistent between the clarification and FR-008? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Can bar-time equality be measured objectively (to the microsecond)? [Measurability, Spec §SC-001]
- [x] CHK012 Is the fixed-120 failure mode expressed as a planted case the test must reject? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 Are tempo changes and a non-4/4 meter covered by acceptance scenarios? [Coverage, Spec §US1]
- [x] CHK014 Are empty, unknown, unpitched and late-starting parts and an undeclared tempo addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is a scenario given showing the chords depend on the played notes (transposed input)? [Coverage, Spec §US2]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 Are determinism and the Qt-free core stated? [Non-Functional, Spec §FR-007]
- [x] CHK017 Is the harmonizer dependency named and are later parts (surfaces, tempo estimation) declared out of scope? [Dependency, Spec §Assumptions, §Dependencies]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
