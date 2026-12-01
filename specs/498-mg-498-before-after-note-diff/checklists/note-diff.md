# Note Diff Requirements Quality Checklist: MG-498

**Purpose**: Reviewer-owned unit tests for the requirements of MG-498 (exact-note fixture, labels, noncolour cues,
read-only behaviour, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Is the note identity rule (stable ID) and each change kind defined unambiguously? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all fields compared for a changed note listed, with the fields deliberately not compared named? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK003 - Is the content of each change sentence (track, bar, beat, tick, pitch name, length, velocity, before -> after) specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the summary wording defined including the unchanged and locked counts? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "the shown version" (before side) defined for both base and candidate-pair comparisons? [Clarity, Clarifications]
- [ ] CHK006 - Is the ordering of changes defined precisely enough to be compared with the overlay? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the bar/beat convention (1-based, own meter map) stated? [Clarity, Spec Assumptions]

## Requirement Consistency

- [ ] CHK008 - Are the cue symbols consistent with the existing MG-427 overlay badges? [Consistency, Spec §FR-003]
- [ ] CHK009 - Is the "changed" definition consistent with the counts stored in candidate records (MG-363)? [Consistency, Spec §SC-002]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the independence of the fixture defined (expected list written literally, ID-keyed oracle for pairs)? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK011 - Is "nothing changes by looking" measurable (events written)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are identical songs, out-of-range notes, track moves and locked notes addressed? [Coverage, Spec Edge Cases]
- [ ] CHK013 - Are different-base candidate pairs and missing candidates covered with error behaviour? [Coverage, Spec §FR-006]

## Non-Functional Requirements

- [ ] CHK014 - Is the noncolour requirement explicit for every change and the legend? [Coverage, Spec §NFR-002, §FR-007]
- [ ] CHK015 - Are keyboard requirements for the list and its link to the roll selection specified? [Coverage, Spec US2, §FR-007]
- [ ] CHK016 - Is it stated that no provider is contacted and nothing is written? [Coverage, Spec §FR-008]
- [ ] CHK017 - Is the Qt-free core constraint stated? [Completeness, Spec §NFR-001]

## Dependencies and Assumptions

- [ ] CHK018 - Are dependencies on MG-427, MG-363 and MG-497 named with data ownership left in those stores? [Dependency, Spec header]
- [ ] CHK019 - Is the exclusion of controllers, chords, sections and plans (MG-383 scope) explicit? [Assumption, Spec Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (19 items).
