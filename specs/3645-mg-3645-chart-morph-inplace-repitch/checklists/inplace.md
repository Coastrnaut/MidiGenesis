# In-place Re-pitch Requirements Quality Checklist (MG-3645)

**Purpose**: Unit tests for the requirements of the chart-morph in-place re-pitch mode.
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met (evaluated by the feature agent at the
lead's request, CLAUDE.md "review checklists before implement"); it does not mean the implementation is done.

## Field preservation

- [x] CHK001 Is the set of fields that may change (pitch; duration only by reported trims) stated exactly? [Clarity, Spec §FR-002, FR-004]
- [x] CHK002 Is note count and order preservation stated without exceptions, and is the one refusal case named? [Completeness, Spec §FR-002, FR-004, FR-005]
- [x] CHK003 Are locked notes, `indices` and `input_policy` interactions specified? [Coverage, Spec §FR-012, Clarifications]

## Pitch choice and key

- [x] CHK004 Is the guide (op run, register, chords, seed, parameters) defined? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 Is the note-to-guide mapping defined for chords and single notes, including tie-breaks? [Clarity, Spec §FR-003]
- [x] CHK006 Is the fallback when no guide note sounds at an onset defined (last earlier, first later)? [Edge Case, Spec §FR-003]
- [x] CHK007 Is "in key" defined, including charts without a declared key? [Clarity, Spec §FR-004, Clarifications]

## Overlaps

- [x] CHK008 Are same-onset and later-onset same-pitch collisions each resolved by a stated deterministic rule? [Completeness, Spec §FR-004]
- [x] CHK009 Is the trim report's content specified (index, duration before and after)? [Clarity, Spec §FR-004]
- [x] CHK010 Is the collision with locked notes outside the section covered? [Edge Case, Spec §FR-004]

## Refusals

- [x] CHK011 Is one refusal code with op name and reason specified for every refusal cause of the mode? [Consistency, Spec §FR-005]
- [x] CHK012 Are percussion lanes and invalid parameters covered by existing codes? [Coverage, Spec §Edge Cases, FR-006]

## Catalogue governance

- [x] CHK013 Is the exact op list (29) given, with the adapter-owning motif ops excluded by name? [Completeness, Spec §FR-001]
- [x] CHK014 Are contract rows (fixtures, effect verdict) and replay (seeds, lanes) quantified? [Measurability, Spec §FR-007, FR-008, SC-003]
- [x] CHK015 Is non-regression of other editors and of the policy filters required? [Consistency, Spec §FR-010, FR-013, SC-005]
- [x] CHK016 Is the catalogue reclassification stated? [Completeness, Spec §FR-013]

## No-op explanation

- [x] CHK017 Is it required to reproduce each reported no-op on a synthetic clavinet lane and record cause and resolution? [Completeness, Spec §FR-009, SC-004]
- [x] CHK018 Is the privacy of Music's repros stated (synthetic fixtures only)? [Assumption, Spec §Assumptions]

## Notes

- Fixed during review: FR-003 rank formula written out; FR-005 lists every refusal cause.
