# Tuning Fidelity Checklist: Tuned notes keep their tuning (MG-3916)

**Purpose**: Requirements quality of key tuning, the not-kept cases, report items and unchanged bytes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the message that keeps a note in tune named, with where it goes relative to the note? [Completeness, Spec §FR-001] — FR-001: key tuning message before the note; contract names the bytes.
- [x] CHK002 Is the restoring step after the note specified? [Completeness, Spec §FR-001] — FR-001: restoring message after it; Edge Cases: the key returns to equal temperament.
- [x] CHK003 Is the selection of the tuning program on the channel specified? [Completeness, Spec §Clarifications] — Clarifications: program 0, selected once per channel.
- [x] CHK004 Are all cases where a note still cannot be kept listed? [Completeness, Spec §FR-003] — FR-003 (fixed in this review): same-key overlap or a bend change during the note on every channel; unreadable record.

## Requirement Clarity

- [x] CHK005 Is "within 1 cent of its tuned pitch" defined against a stated reference pitch? [Clarity, Spec §SC-001] — SC-001 (fixed in this review) and FR-001: key plus the tuning's shift for the pitch class.
- [x] CHK006 Is the detail text of each report item given exactly? [Clarity, Spec §FR-002, data-model] — FR-002 quotes the changed text; data-model.md gives the dropped texts.
- [x] CHK007 Is it stated how the channel's own bend affects a key-tuned note? [Clarity, Gap] — FR-001 (added in this review): the key tuning allows for the channel's bend at the note's start.

## Requirement Consistency

- [x] CHK008 Do the not-kept cases agree between the spec, the plan and the data model? [Consistency, Spec §FR-003] — FR-003, plan Summary and data-model notKept now name the same two cases.
- [x] CHK009 Is "byte-identical" consistent for songs without tuning and tuned songs without gaps? [Consistency, Spec §FR-004] — FR-004 names both, and the plan's Constraints agree.

## Acceptance Criteria Quality

- [x] CHK010 Is each success criterion tied to a named fixture or case? [Measurability, Spec §SC-001..SC-004] — SC-001 tuning fixture, SC-002 overlap case, SC-003 song without tuning, SC-004 planted report.
- [x] CHK011 Is the planted fault named with its expected outcome? [Measurability, Spec §SC-004] — SC-004: still-dropped, refused.

## Scenario and Edge Case Coverage

- [x] CHK012 Is the unreadable tuning record covered by a scenario? [Coverage, Spec §Scenario 3] — Scenario 3.
- [x] CHK013 Is a later note of the same key after a key-tuned note covered? [Edge Case, Spec §Edge Cases] — Edge Cases: the key returns after the note.
- [x] CHK014 Are drum parts addressed? [Edge Case, Spec §Edge Cases] — Edge Cases: drum parts never tuned.

## Dependencies and Assumptions

- [x] CHK015 Is the limit of synths that ignore the message stated? [Assumption, Spec §Assumptions] — Assumptions: synths that ignore the message.
- [x] CHK016 Is the goldens re-check named? [Assumption, Spec §Assumptions] — Assumptions: re-checked in T001.
- [x] CHK017 Is the shared file with MG-3917 noted? [Dependency, Spec §Assumptions] — Assumptions: MG-3917 runs after this part.
- [x] CHK018 Is the offline, no-spend rule for the test stated? [Non-Functional, Spec §FR-005] — FR-005.

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
