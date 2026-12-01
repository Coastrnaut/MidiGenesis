# Version Diff Requirements Checklist: MG-383 Version diff

**Purpose**: Unit tests for the requirements of the version diff (reviewer-owned; requirement quality, not implementation)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied. Generated items stay unchecked.
Defaults (autonomous run): depth standard, audience reviewer (lead), focus identity rules and lock visibility.

## Requirement Completeness

- [x] CHK001 Are the identity rules for every compared element (notes, tracks, chords, sections, constraints, plan, song settings) stated? [Completeness, Spec §FR-001..FR-007, Clarifications]
- [x] CHK002 Is the complete list of compared fields per element given? [Completeness, Contract]
- [x] CHK003 Are all lock kinds (note, track, chord, section, region) named as reported subjects? [Completeness, Spec §FR-004]
- [x] CHK004 Are the ways to name a version (revision id, branch, named version) and the unknown refusal specified? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK005 Is "move" defined unambiguously (start or track change of the same ID)? [Clarity, Clarifications]
- [x] CHK006 Is the consequence of position identity for chords and sections (a moved chord = removed + added) documented? [Clarity, Assumptions]
- [x] CHK007 Is "independent fixture" defined so the oracle cannot share code with the diff? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Is the separation of lock changes from content changes consistent across US2, FR-001 and FR-004? [Consistency]
- [x] CHK009 Are plan comparison rules consistent with the MG-320 "never compile" rule? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-003 expressed as exact counts (0 extras, exact oracle match, 0 changes)? [Measurability]
- [x] CHK011 Is the performance criterion (SC-004) bounded to a stated host and build type rather than a universal claim? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are identical versions, unknown names and unverifiable content covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the cross-branch reuse of the same note ID addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Are notes of added or removed tracks covered? [Coverage, Contract]

## Non-Functional Requirements

- [x] CHK015 Is it stated that comparing writes nothing and needs no provider or network? [Security, Spec §FR-009]
- [x] CHK016 Is a screen-reader friendly summary required? [Accessibility, Spec §FR-011]
- [x] CHK017 Does the summary avoid score text, paths and credentials (ids and counts only)? [Privacy, Plan]

## Dependencies and Assumptions

- [x] CHK018 Are dependencies on MG-320, MG-377, MG-380 and MG-382 recorded? [Dependency, Spec §Design basis]
- [x] CHK019 Is the decision not to add chord/section IDs (no migration) justified and reversible? [Assumption]
- [x] CHK020 Is the absence of a GUI comparison view in this feature stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; history-neutral branch switch with origin guard, ID-matched diff, conflict-keeping three-way merge, keep-current default choices and restore-as-new cross-checked against oracles.
