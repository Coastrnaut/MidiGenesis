# Byte Safety Checklist: Note release velocity is kept

**Purpose**: Review the requirements that keep every existing song, chart and export byte-identical while the person's imports keep release velocity
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are the exact reading paths that keep the release velocity named, and all others stated to read as before? [Completeness, Spec §FR-002, §FR-007, §Clarifications]
- [x] CHK002 - Is the stored form for notes without a release velocity stated to be unchanged? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK003 - Is the value written for notes without one (64) stated? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the import report's behaviour stated for kept and not-kept values? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is the value range defined, including what 0 and 64 mean? [Clarity, Spec §Clarifications, data-model.md]
- [x] CHK006 - Is "edits that keep a note" listed concretely? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the pairing rule for overlapping same-key notes stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Do the spec, research and contract agree on which readers keep the value? [Consistency]
- [x] CHK009 - Is the stored form consistent with older readers (extra value ignored)? [Consistency, research.md]

## Acceptance Criteria Quality

- [x] CHK010 - Is the round-trip case measurable end to end (import, edit, save, open, export)? [Measurability, Spec §SC-001]
- [x] CHK011 - Is byte identity measured by existing golden and pin checks without new goldens? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are new notes (generator, MGL, studio) stated to have no release velocity? [Coverage, Spec §Clarifications]
- [x] CHK013 - Are damaged files opened leniently covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are copies and merged notes covered? [Edge Case, Spec §Edge Cases]

## Guard Rail

- [x] CHK015 - Is it stated that chart commands, decompiling and analysis never take the value into a written song? [Guard rail, Spec §User Story 2]
- [x] CHK016 - Is the reason the guard rail holds stated (MidiGenesis-made notes never carry a value)? [Assumption, checklists/requirements.md]
- [x] CHK017 - Is showing or editing the value explicitly out of scope? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
