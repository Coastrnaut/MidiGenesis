# Locator Requirements Quality Checklist: MG-2633 AC-1

**Purpose**: Unit tests for the requirements of the location report, tolerance, compatibility and split
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Location report

- [x] CHK001 - Are all fields of a location entry (both spans with track, voice, ticks, bars; run length; source) listed? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the choice among several runs for one voice pair defined (longest, earliest on ties)? [Clarity, Spec §FR-003]
- [x] CHK003 - Is the entry order and the cap with its dropped count defined? [Clarity, Spec §FR-006]
- [x] CHK004 - Is "not located" defined with its reason for whole-piece-only hits? [Completeness, Spec §FR-004]

## Tolerance

- [x] CHK005 - Is the tolerance stated in measurable terms (interval equality, rhythm ignored, min 6 notes, 0 mismatches)? [Measurability, Spec §FR-002]
- [x] CHK006 - Is "voice" defined by reference to the MG-687 voice lines? [Clarity, Spec §FR-002]

## Compatibility

- [x] CHK007 - Is the top mode required to stay byte-identical? [Consistency, Spec §FR-005, §SC-003]
- [x] CHK008 - Is it stated that locations never change the outcome or threshold? [Consistency, Clarifications]
- [x] CHK009 - Is the handling of the studio answer schema and generated reference stated? [Dependency, Clarifications]

## Split and scope

- [x] CHK010 - Are the out-of-scope ACs (AC-2..AC-12) each named with what remains? [Scope, Spec §Scope]
- [x] CHK011 - Are the success criteria tied to planted cases with exact expected values? [Measurability, Spec §SC-001..SC-003]
- [x] CHK012 - Is the synthetic-only material rule stated? [Assumption, Spec §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
