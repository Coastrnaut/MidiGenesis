# Tuning Fidelity Checklist: Tuned notes keep their tuning (MG-3916)

**Purpose**: Requirements quality of key tuning, the not-kept cases, report items and unchanged bytes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the message that keeps a note in tune named, with where it goes relative to the note? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the restoring step after the note specified? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the selection of the tuning program on the channel specified? [Completeness, Spec §Clarifications]
- [ ] CHK004 Are all cases where a note still cannot be kept listed? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is "within 1 cent of its tuned pitch" defined against a stated reference pitch? [Clarity, Spec §SC-001]
- [ ] CHK006 Is the detail text of each report item given exactly? [Clarity, Spec §FR-002, data-model]
- [ ] CHK007 Is it stated how the channel's own bend affects a key-tuned note? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK008 Do the not-kept cases agree between the spec, the plan and the data model? [Consistency, Spec §FR-003]
- [ ] CHK009 Is "byte-identical" consistent for songs without tuning and tuned songs without gaps? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK010 Is each success criterion tied to a named fixture or case? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 Is the planted fault named with its expected outcome? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the unreadable tuning record covered by a scenario? [Coverage, Spec §Scenario 3]
- [ ] CHK013 Is a later note of the same key after a key-tuned note covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are drum parts addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK015 Is the limit of synths that ignore the message stated? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is the goldens re-check named? [Assumption, Spec §Assumptions]
- [ ] CHK017 Is the shared file with MG-3917 noted? [Dependency, Spec §Assumptions]
- [ ] CHK018 Is the offline, no-spend rule for the test stated? [Non-Functional, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
