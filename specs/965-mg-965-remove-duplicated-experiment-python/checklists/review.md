# Requirements Review Checklist: Remove the duplicated experiment Python (MG-965)

**Purpose**: Requirements-quality review of the deletion map, the proof gate, thin calls, the stats oracle, the
script-size check, the enforce switch, research conditions 5 and 10, importers, registration and the E48 pins, inputs
and the build split
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation
is done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is every deleted module and section named with its replacing command and owner feature? [Completeness, Spec §Clarifications, Plan]
- [x] CHK002 Are the duplicated helper copies enumerated per entry? [Completeness, Spec §Clarifications]
- [x] CHK003 Are the names that stay as thin calls enumerated (freeze constants, corpus `load` closure, validity command names)? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the README update scoped (what stays Python and why, where moved pieces live)? [Completeness, Spec §FR-015]
- [x] CHK005 Is the status of stats.py under the enforced thin-wrapper check defined once parity covers every method? [Gap, Spec §FR-004, §FR-006]

## Requirement Clarity

- [x] CHK006 Is the 50-120 line range defined with its counting rule and inclusivity? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "calls the CLI through the generated client" defined by observable rules? [Clarity, Spec §Clarifications]
- [x] CHK008 Is "named exemption" defined with a file, format and non-empty reason? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Is the proof gate stated the same way in FR-007, the clarifications and the plan's deletion map? [Consistency, Spec §FR-007]
- [x] CHK010 Is the `realise` rule consistent between FR-003, User Story 2 and the plan? [Consistency, Spec §FR-003]
- [x] CHK011 Are the protected files of FR-011 the same in SC-005, User Story 3 and the quickstart? [Consistency, Spec §FR-011]
- [x] CHK012 Is the E48 `load_stored` rule consistent with research's checklist row (stays Python, unchanged by hash)? [Consistency, Spec §FR-011]

## Acceptance Criteria Quality

- [x] CHK013 Is each SC measurable? [Measurability, Spec §SC-001..SC-006]
- [x] CHK014 Does the OK-line rule for the new check name its planted copies and FAIL_REGULAR_EXPRESSION? [Acceptance Criteria, Spec §FR-005, §Clarifications]

## Scenario Coverage

- [x] CHK015 Is the unproven-section case covered (stays as exemption, report says so)? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the over-120-lines-by-necessity case covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are in-process importers of smf, validity, corpus and freeze covered with dispositions? [Coverage, Spec §FR-010]
- [x] CHK018 Is the enforce switch's planted failure required? [Coverage, Spec §FR-006]

## Research Conditions

- [x] CHK019 Is condition 10 stated in full for the deleted Python? [Completeness, Spec §FR-008]
- [x] CHK020 Is condition 5 required with a raise map? [Completeness, Spec §FR-009]

## Inputs, Registration, Build Split

- [x] CHK021 Are inputs restricted to dev, synthetic and planted, excluding registered inputs, the holdout and out/? [Coverage, Spec §FR-013]
- [x] CHK022 Is the owner's registration rule quoted with hash-pinned Python included? [Completeness, Spec §FR-011]
- [x] CHK023 Is the build split stated for both checks? [Completeness, Spec §FR-014]
- [x] CHK024 Are theory_reference/ and citations.py protected explicitly? [Completeness, Spec §FR-012]

## Dependencies & Assumptions

- [x] CHK025 Are all predecessor ports named, including those not in the plan's predecessor list (MG-914, MG-917, MG-927)? [Dependency, Spec §Assumptions]

## Notes

- Evaluated right after generation; fixes applied to spec/plan before ticking.
