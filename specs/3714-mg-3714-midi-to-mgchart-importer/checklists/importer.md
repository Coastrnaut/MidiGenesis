# Importer Requirements Quality Checklist: Whole-song MIDI to MGChart importer

**Purpose**: Unit tests for the requirements of MG-3714 (fidelity, refusals, format extension, interfaces)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfactory, not that the code is done.

## Requirement Completeness

- [x] CHK001 Are all four required content levels of the fidelity rules (notes, parts, tempo map, time signatures) covered by a requirement? [Completeness, Spec §FR-003, §FR-005]
- [x] CHK002 Is every refusal code listed with the condition that triggers it? [Completeness, Spec §Edge Cases, contracts/cli.md]
- [x] CHK003 Is every report-only code listed with what it counts? [Completeness, Spec §FR-006, contracts/cli.md]
- [x] CHK004 Is the definition of a part's program given when several program changes on one channel come before its first note, from several tracks? [Gap, Spec §Clarifications]
- [x] CHK005 Is the handling of note-off (release) velocity stated? [Gap]
- [x] CHK006 Are SMF format 2 and SMPTE division covered? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK007 Is "maps to a whole tick" stated as an exact rule for onsets, durations and meta ticks? [Clarity, Spec §FR-003]
- [x] CHK008 Is the section cut rule stated with its limits (200 bars, 4096 notes per lane)? [Clarity, Spec §FR-004]
- [x] CHK009 Is the LANE line's syntax, placement and refusal set unambiguous? [Clarity, Spec §FR-008, contracts/chart-lane.md]
- [x] CHK010 Is the pairing rule of overlapping same-pitch notes defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 Do the refusal and report-only code lists agree between spec and contracts? [Consistency]
- [x] CHK012 Are the CLI exit codes consistent between the Clarifications and contracts/cli.md? [Consistency]
- [x] CHK013 Does the size limit (16 MiB) agree across FR-013, the clarifications and the contracts? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 Can SC-001..SC-006 be measured without judgement? [Measurability, Spec §Success Criteria]
- [x] CHK015 Does each user story have Given/When/Then scenarios? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK016 Are files with no tempo or no time signature covered? [Coverage, Spec §Clarifications]
- [x] CHK017 Are duplicate and redundant meta events covered? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is the behaviour for more parts than lanes defined? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Constraints

- [x] CHK019 Is the Qt-free, I/O-free core constraint stated? [Constraint, Spec §FR-012]
- [x] CHK020 Is determinism of output stated and measurable? [Spec §FR-011, §SC-003]
- [x] CHK021 Is the rule that no dataset file is used in tests or committed stated? [Privacy, Spec §Assumptions]
- [x] CHK022 Is the unchanged behaviour of existing charts (no LANE line) stated and measurable? [Spec §FR-008, §SC-004]

## Dependencies and Assumptions

- [x] CHK023 Is the dependency on MG-3713's comparator and its pairing documented? [Assumption, Spec §Assumptions]
- [x] CHK024 Is the frozen fidelity rule file identified by hash? [Traceability, Spec §Input]
