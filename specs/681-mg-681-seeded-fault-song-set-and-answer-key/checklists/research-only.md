# Research-only Requirements Quality Checklist: Seeded-fault song set and answer key

**Purpose**: Validate that the fault-set requirements are complete, unambiguous and reproducible before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implemented.

## Requirement Completeness

- [x] CHK001 - Are all five fault classes named and defined in one frozen place? [Completeness, Spec §FR-001, research D3]
- [x] CHK002 - Is every answer-key field a locator needs (class, track, section, bars, ticks, edit, hashes) listed? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the seed rule fixed before any run and recorded in the key? [Completeness, Spec §FR-004, research D4]
- [x] CHK004 - Are the manifest contents (key, README, per-song canonical and SMF hashes) specified? [Completeness, Spec §FR-007]
- [x] CHK005 - Are the refusal codes listed and is a refusal required instead of a silent skip or class swap? [Completeness, Spec §Edge Cases, data-model]

## Requirement Clarity

- [x] CHK006 - Is each class relation stated precisely enough to check from the label alone (semitone, octave, bar, 12 % drift, 3 copies)? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "the ceiling" for the recurrence class defined (the original song's exact recurrence, MG-671 measure)? [Clarity, Spec §FR-006]
- [x] CHK008 - Is the meaning of song-level faults' track field defined (null, -1)? [Clarity, contracts/fault-labels.md]
- [x] CHK009 - Is "the bass track" defined for songs without a Bass-role track? [Clarity, research D3]

## Requirement Consistency

- [x] CHK010 - Do spec FR-006, research D3 and the README definitions agree on every class? [Consistency, Spec §FR-006]
- [x] CHK011 - Is the "additions to R6-018, never a second generator" rule consistent with the plan's file layout? [Consistency, Clarifications Q1, plan Structure Decision]
- [x] CHK012 - Is the removal of the diagnosis arms stated consistently (FR-009, Clarifications Q2)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Are the success criteria countable (120 pairs, >= 20 faults for 4 of 5 classes, 0 problems, 100 % hashes)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Are at least four tampering kinds named as acceptance cases? [Measurability, Spec §US2, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are lock, drum-track and uncompilable-song cases addressed? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is regeneration (byte-identical) separated from experiment output (`--midi-out`, not committed)? [Coverage, Spec §Assumptions, quickstart]

## Non-Functional, Dependencies and Provenance

- [x] CHK017 - Is offline-only, 0 USD stated? [Non-functional, Spec §FR-010, Clarifications Q3]
- [x] CHK018 - Are the input songs' provenance (frozen R6-004 fixtures, compile seed) and the MG-675 predecessor named? [Dependency, Spec §Input, data-model]
- [x] CHK019 - Is the replacement of the prompt's Python generator by C++ recorded as a reversible decision with its reason? [Assumption, Spec §Assumptions]
- [x] CHK020 - Is the evidence named (CTest name, committed key and manifest paths)? [Traceability, Spec §FR-008, SC-004]

## Notes

- Reviewed 2026-12-05 against spec.md, plan.md, research.md, data-model.md and contracts/fault-labels.md. CHK010 needed
  a spec fix (FR-006 register_collision, tempo_drift and recurrence wording aligned with research D3) before ticking.
