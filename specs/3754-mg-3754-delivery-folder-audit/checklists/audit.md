# Audit Requirements Quality Checklist: MG-3754

**Purpose**: Review the audit's requirements before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Completeness

- [x] CHK001 Is the manifest format fully defined (columns, separators, comments, header)? [Completeness, Spec §Clarifications]
- [x] CHK002 Are all five finding kinds defined with their output form? [Completeness, Spec §Clarifications, contracts/cli.md]
- [x] CHK003 Are exit codes defined for success, findings, usage, unreadable input and holdout? [Completeness, Spec §Clarifications]

## Clarity

- [x] CHK004 Is "stray file" defined, including subfolders and the manifest itself? [Clarity, Spec §Clarifications]
- [x] CHK005 Is "tracks as declared" defined (named tracks, file order)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "programs as declared" defined (first program, `-` for none)? [Clarity, Spec §Clarifications]

## Consistency

- [x] CHK007 Do spec, data model and contract use the same kind names and order? [Consistency]
- [x] CHK008 Is exit 5 for findings consistent with the other check commands? [Consistency, research.md]

## Acceptance Criteria Quality

- [x] CHK009 Are AC-1 and AC-2 measurable (exit code, named files)? [Measurability, Spec §SC-001..002]
- [x] CHK010 Is determinism measurable (byte-identical output)? [Measurability, Spec §SC-004]

## Edge Cases

- [x] CHK011 Are malformed lines, duplicate entries and escaping paths covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is a non-MIDI file with TRACKS covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK013 Is the read-only guarantee stated? [Coverage, Spec §FR-006]
- [x] CHK014 Is the Qt-free placement of the audit stated? [Dependency, plan.md]
- [x] CHK015 Are test inputs planted (no delivered album)? [Assumption, Spec §Assumptions]

## Notes

- Reviewed after generation; items ticked only when met.
