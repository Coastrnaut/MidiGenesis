# Compatibility Oracle Requirements Checklist: MG-2824

**Purpose**: Requirements quality of the `auto log --run 1` before/after and album-route oracle
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are both output forms (JSON, text) named for the before/after comparison? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the event between "before" and "after" defined (one album run in the same project)? [Completeness, Spec §Input glossary]
- [ ] CHK003 Are the album-route markers named (album_run, album_stop, no run_end)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is "byte for byte" defined, including what normalisation is allowed? [Clarity, Spec §FR-002]
- [ ] CHK005 Is the empty-output case resolved? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is the album run's number stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 Do the song-route assertions agree with MG-1137 A6 (no album_run, run_end present)? [Consistency, Spec §FR-004]
- [ ] CHK008 Does the catalogue assertion agree with MG-1137 A7 (neither selector required)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 Are the success criteria countable (2 of 2 forms, 1 album stop, 0 run ends)? [Measurability, Spec §SC-001..SC-002]

## Constraints

- [ ] CHK010 Are offline, no provider and no spend stated? [Constraint, Spec §FR-001]
- [ ] CHK011 Is "no product, MG-1137 test or golden change" stated? [Constraint, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state and does not change the markers.
