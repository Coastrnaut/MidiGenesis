# Guided export CLI Requirements Quality Checklist: MG-1528

**Purpose**: Requirements-quality review of the guided export CLI (question parity, answers, replace confirmation,
byte equality, planted contrast)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all seven studio questions and the name question listed by name and in order? [Completeness, Spec §US1/AS1, SC-002]
- [x] CHK002 - Is the source of truth for the question list (one shared list checked against the dialog) stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the folder's role (given on the command line, not asked) stated and justified? [Completeness, Spec §Assumptions]
- [x] CHK004 - Are the replace confirmation's default and its "nothing written" outcome specified? [Completeness, Spec §FR-003, US1/AS3]
- [x] CHK005 - Is the planted contrast defined (one question removed from a command transcript) with its expected failure? [Completeness, Spec §US2/AS2, SC-003]

## Requirement Clarity

- [x] CHK006 - Are the accepted answers (y, yes, n, no, empty) and the meaning of empty defined? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the question line format, including how the default is shown, defined? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "same files" defined as the same names and the same bytes? [Clarity, Spec §FR-004, SC-001]
- [x] CHK009 - Is "the same text" defined as the dialog's label without the keyboard mnemonic? [Clarity, Spec §US2/AS1]
- [x] CHK010 - Is "the format question" of the fail case interpreted explicitly? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK011 - Do the edge case for an invalid answer and the contract agree on the retry count and exit code? [Consistency, Spec §Edge Cases, contracts/export-guided.md]
- [x] CHK012 - Is the section-clips rule without sections consistent with the studio's greyed-out box (answer counts as no)? [Consistency, Spec §Edge Cases, research R4]
- [x] CHK013 - Is "no program changes" mapped consistently (yes means program changes are left out) in spec and data model? [Consistency, data-model.md]

## Acceptance Criteria Quality

- [x] CHK014 - Are both answer sets of SC-001 fully stated, including the planted song's muted track? [Measurability, Spec §SC-001]
- [x] CHK015 - Is the number of questions (7 plus name) a countable criterion? [Measurability, Spec §SC-002]
- [x] CHK016 - Is the test named, so its evidence log can be found? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are end of input, nothing selected, and audio failure addressed? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the alternate flow with changed answers covered by a scenario? [Coverage, Spec §US1/AS2]

## Non-Functional, Dependencies and Constraints

- [x] CHK019 - Is the offline rule (no provider, no audio device, writes only into the chosen folder) stated? [Non-Functional, Spec §FR-007, Clarifications]
- [x] CHK020 - Is it stated that the dialog, its files and existing commands stay unchanged? [Constraint, Spec §FR-005, SC-004]
- [x] CHK021 - Is the no-skip rule (answers only from standard input, no flags that bypass questions) stated? [Constraint, Spec §Clarifications, FR-002]
- [x] CHK022 - Is the dependency on the studio dialog (MG-524) as the reference recorded? [Dependency, Spec §Assumptions]

## Notes

- Reviewed against spec.md, plan.md, research.md, data-model.md and contracts/export-guided.md on 2026-12-22.
  CHK014 failed on first review (the changed answer set and the muted track were not stated); SC-001 was fixed, then
  ticked.
