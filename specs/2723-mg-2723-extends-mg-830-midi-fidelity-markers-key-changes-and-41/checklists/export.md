# Export Checklist: MG-2723 plan marks and provenance reader

**Purpose**: Requirement quality for plan marks, byte identity, the provenance reader, the MG-2722 split and planted failures
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all fields of each plan mark named (section, motif, motif note)? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the placement (track and tick) of each plan mark stated? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the files that carry plan marks named for both export routes? [Completeness, Spec §Clarifications]
- [ ] CHK004 Are the six read-back fields of the provenance reader named? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Are the valid ranges of every plan-mark value defined (energy, tension, bars, pitch, text lengths)? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the matching rule of a motif-note mark to notes defined (track, start, pitch)? [Clarity, Spec §Edge Cases]
- [ ] CHK007 Is the matching rule of a section mark to an imported section defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Do the scope split statements agree that MG-2723 does not touch lock identity, merge report, key trust or the every-surface report? [Consistency, Spec §Scope split]
- [ ] CHK009 Is the plan-marks option stated as separate from song marks consistently? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Does each of ac01..ac05 have a named planted failure? [Measurability, Spec §FR-006]
- [ ] CHK011 Is byte identity without the option measurable (goldens unchanged, bytes equal)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is a damaged or unmatched plan mark's outcome defined, with the warning code and count? [Coverage, Spec §Clarifications]
- [ ] CHK013 Is the reader's result for an unmarked file defined so that no involvement is invented? [Coverage, Spec §FR-004]
- [ ] CHK014 Is a licence present without a mark covered? [Edge Case, Gap]

## Non-Functional

- [ ] CHK015 Are the offline, Qt-free and planted-fixtures-only constraints stated? [Non-Functional, Spec §FR-007]
