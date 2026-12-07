# Requirements Review Checklist: `studio mgl ablate` and `studio plan set` (MG-918)

**Purpose**: Unit tests for the requirements (CLI contract, byte identity with E02/E03, equivalence inputs, condition 9,
error mapping) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean code is done.
Reviewer: the slot agent, evaluating against spec.md, plan.md, data-model.md and contracts/plan-rewrite-cli.md.

## Requirement Completeness

- [x] CHK001 Are all five ablation kinds and their E02 arm names specified? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are all result keys of `mgl ablate` listed, including their values when not applicable? [Completeness, Spec §FR-002, Contract]
- [x] CHK003 Are all result keys of `plan set` listed, including null cases for energy, section and probe_track? [Completeness, Spec §FR-008, Contract]
- [x] CHK004 Is the written-file rule (join, final newline, encoding) defined for both commands? [Completeness, Spec §FR-003, §FR-007]
- [x] CHK005 Are the probe-track conditions (swing always, velocity only without a drums engine) stated? [Completeness, Spec §FR-006, Story 2]
- [x] CHK006 Is the FOLLOW HARMONY rule stated as a requirement, not only as a scenario? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK007 Is "unchanged statements" (the not_applicable test) defined against E02's own comparison? [Clarity, Spec §FR-002]
- [x] CHK008 Are number formats named exactly (`:g`, `:.2f`, round half to even)? [Clarity, Spec §FR-005, §FR-007]
- [x] CHK009 Are value ranges for `--value` and `--energy` quantified? [Clarity, Clarifications, Contract]
- [x] CHK010 Is "line" in `changed` defined (1-based, of the input split)? [Clarity, Spec §FR-008, Data model]
- [x] CHK011 Is the looped repeat count defined (round of total/pick bars, at least 1, first VERSE else first)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK012 Do status names agree between spec, contract and clarifications (ablated / not_applicable)? [Consistency]
- [x] CHK013 Does the exit-code set agree between FR-009, Story 3 and the contract? [Consistency]
- [x] CHK014 Is the opt-in probe consistent with the byte-identity success criterion SC-002? [Consistency, Spec §FR-006, §SC-002]
- [x] CHK015 Is the LF-writing assumption consistent with the E03 equivalence target (edit_plan's returned text)? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK016 Is SC-001 measurable (every development plan x five kinds, zero differing cases)? [Measurability, Spec §SC-001]
- [x] CHK017 Is SC-002 measurable (plans x five params x 11 levels plus interaction values)? [Measurability, Spec §SC-002]
- [x] CHK018 Are the four CTest names stated exactly? [Measurability, Spec §SC-003, Input]

## Scenario and Edge Case Coverage

- [x] CHK019 Are error flows (non-number ENERGY, 0-bar loop, missing file, existing output, unknown kind/param) specified with exit codes? [Coverage, Edge Cases, Contract]
- [x] CHK020 Is the no-SECTION plan covered for flat and looped? [Edge Case]
- [x] CHK021 Is a plan with no carrier for the parameter covered? [Edge Case]
- [x] CHK022 Are line-break variants (CRLF, other splitlines breaks) covered? [Edge Case]
- [x] CHK023 Is the uncompilable-plan case covered? [Coverage, Story 1 scenario 5]
- [x] CHK024 Is `--dry-run` behaviour defined? [Coverage, Story 3, §FR-009]

## Non-Functional, Inputs and Evidence

- [x] CHK025 Are allowed equivalence inputs limited to D/S/P and the forbidden ones named? [Spec §FR-010, Clarifications]
- [x] CHK026 Is condition 9 stated with the exact key list the migrations read and a failing key-presence test? [Spec §FR-011, Contract]
- [x] CHK027 Are determinism and no-absolute-path output required? [Spec §FR-009, §SC-005]
- [x] CHK028 Are the evidence logs named (equivalence.md with oracle script, inputs by class, verdicts)? [Plan, Traceability]
- [x] CHK029 Is "scripts/experiments unchanged" stated? [Spec §FR-012]

## Dependencies and Assumptions

- [x] CHK030 Are the dependencies on MG-917's command-scoped flags and file-input rows documented? [Assumptions]
- [x] CHK031 Are the known differences from the Python (names, opt-in probe, LF, ASCII patterns) recorded? [Assumptions, Research D2-D5]

## Review notes

- CHK007 fixed: FR-002 now names E02's item-by-item statement comparison.
- CHK010 fixed: FR-008 counts lines as str.splitlines() splits the input.
- CHK011 fixed: FR-005 names Python round (half to even).
- CHK019 fixed: a non-UTF-8 plan is an edge case with exit 4 (spec Edge Cases, contract exit table).
- Result: 31/31 met after the fixes.
