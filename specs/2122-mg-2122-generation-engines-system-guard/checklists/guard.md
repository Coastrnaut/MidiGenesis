# Guard Requirements Quality Checklist: Guard the evolve search against degenerate bass

**Purpose**: Unit tests for the requirements of MG-2122 (completeness, clarity, consistency, testability, compatibility)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation progress.

## Requirement Completeness

- [ ] CHK001 Are both halves of AC-1 (collapse flagged, winner keeps half) covered by separate functional requirements? [Completeness, Spec §FR-002, §FR-005]
- [ ] CHK002 Is the bass line being measured (which notes count when a track holds chords) defined? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the exact diagnostic codes for the alarm and the hard finding named? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK004 Is the source/version requirement for the new bands stated? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Is "collapse" quantified with explicit thresholds (ratio and distinct-pitch count, minimum note count)? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "keeps half the original bass notes" defined as a count rather than note identity? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the scope of tools covered (search only, not refine or rank) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the spec FRs and the contract give the same thresholds, codes and levels? [Consistency, Spec §FR-002/003, contracts/bass-guard.md]
- [ ] CHK009 Is the "alarm only" clarification consistent with the reject in FR-003 (alarm never rejects; reject comes from the separate band)? [Consistency, Spec §Clarifications]
- [ ] CHK010 Do FR-007 and FR-009 agree that the melody table and guards block stay unchanged except the note text? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 Is the planted failure (guard step skipped) described precisely enough to know what the test must catch? [Measurability, Spec §SC-003]
- [ ] CHK012 Can SC-002 be verified independently of the search's own report? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are empty-before regions, pedal basses and short fills addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are non-Bass tracks explicitly excluded? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the guards-off behaviour (no step, unchanged response) specified? [Coverage, Spec §FR-006]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK016 Are determinism and the Qt-free core constraint stated? [Non-Functional, Spec §FR-007]
- [ ] CHK017 Is the heuristic nature of the bands (not a quality judgement) stated? [Assumption, Spec §Assumptions]
- [ ] CHK018 Are the dependencies (MG-622 guards, evolve.search gene regions) listed? [Dependency, Spec §Dependencies]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
