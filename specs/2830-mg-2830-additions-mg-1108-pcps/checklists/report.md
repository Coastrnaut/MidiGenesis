# Report Data and Fixture Checklist: MG-2830

**Purpose**: Requirements-quality review of the key report denominator, track breakdown and joined fixture
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement text satisfies the item.

## Requirement Completeness

- [x] CHK001 - Is every new report field named with its type and meaning? [Completeness, Spec §FR-001, §FR-002, data-model.md]
- [x] CHK002 - Is the set of excluded tracks defined precisely (which roles)? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the fixture's contents and the join key to the prompt text specified? [Completeness, Spec §FR-004, §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is "duration" defined as a unit (ticks, not seconds)? [Clarity, Spec §Assumptions]
- [x] CHK005 - Is the rounding rule for the share identity stated? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the F# bound stated with its threshold, scope (overall and per track) and which tracks count (with at least one note)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK007 - Is the per-track bound consistent with the clarification on what happens when one instrument fails it? [Consistency, Spec §FR-005, §Clarifications]
- [x] CHK008 - Are the byte-identity promises (default output, replay, songs, MIDI hashes) consistent between FR-006, the contract and the clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 - Are success criteria countable per arm and pitch class? [Measurability, Spec §SC-001..SC-003]
- [x] CHK010 - Are the planted faults named? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the empty-song and empty-track cases defined? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the no-option run covered (no key report at all)? [Coverage, Spec §US1 scenario 3]

## Dependencies and Assumptions

- [x] CHK013 - Are the existing tests that must keep passing named? [Dependency, Spec §SC-005]
- [x] CHK014 - Is the "no generator change" boundary stated with the rule for goldens? [Assumption, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
