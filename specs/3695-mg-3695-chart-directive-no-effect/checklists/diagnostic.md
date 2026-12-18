# Diagnostic requirements quality: MG-3695

**Purpose**: review the requirements for the new CHART 3 warning: its scope, versions, rules id, reference and
non-effects.
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement quality criterion met. `/speckit-implement` reads these markers but does
not change them.

## Completeness

- [x] CHK001 Is the set of directives that get the warning stated exactly, and tied to the reference? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are the code, severity, version and location of the diagnostic all stated? [Completeness, Spec §FR-001, Data model]
- [x] CHK003 Is the rules-id change stated for each version, with CHART 1 and CHART 2 unchanged? [Completeness, Spec §FR-002, §FR-004]

## Clarity and consistency

- [x] CHK004 Is it clear which SOUND lines get the warning, given that erroneous lines do not? [Clarity, Spec §Clarifications, US1 AS3]
- [x] CHK005 Is the relationship with the existing `chart.note.program` stated, with no conflict? [Consistency, Spec §FR-005, US1 AS2]
- [x] CHK006 Is the supersession of MG-3620 FR-19's literal id stated without editing the gated spec? [Consistency, Spec §Clarifications]

## Non-effects (acceptance)

- [x] CHK007 Are MIDI identity, acceptance, exit codes and factory holds each stated as unchanged, and each measurable? [Measurability, Spec §FR-003, §FR-007, SC-003]
- [x] CHK008 Is CHART 2 byte-identity of the check output defined in a way that can be measured? [Measurability, Spec §FR-002, SC-002]

## Reference and edge cases

- [x] CHK009 Are the reference changes listed (table row, the two entries) with the test that guards them? [Completeness, Spec §FR-006, US3]
- [x] CHK010 Are the edge cases (several lines, PROGRAM in a drum pattern, factory song) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is the effect on Music's numbers and on the MG-3680 re-proof stated? [Assumption, Spec §Assumptions]
