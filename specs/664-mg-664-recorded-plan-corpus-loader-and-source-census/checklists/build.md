# Build Requirements Quality Checklist: Recorded-plan corpus loader and source census

**Purpose**: Unit tests for the requirements of MG-664 (R6-220), build domain set, merge-gate depth
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)
**Audience**: autonomous feature agent and the lead at merge

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Scenarios]
- [x] CHK002 Are the handling rules for each planted defect (identical duplicate, conflicting duplicate, hash mismatch, unknown source) all specified? [Completeness, Spec §US1, FR-002, FR-004, FR-005]
- [x] CHK003 Is every recorded source the loader must read enumerated, and is reading anything else excluded? [Completeness, Spec §FR-001]
- [x] CHK004 Are all record fields enumerated, including the rule for fields a source does not record? [Completeness, Spec §FR-003]
- [x] CHK005 Are all census sections enumerated, including unlisted directories and the A4 statement? [Completeness, Spec §FR-006]
- [x] CHK006 Is the single-reader rule specified with a negative (planted) case? [Completeness, Spec §US4, FR-010]
- [x] CHK007 Are calls without a result (killed in flight, uncertain not resent) covered? [Coverage, Spec §Edge Cases]

## Clarity

- [x] CHK008 Is "accepted plan" defined in measurable terms? [Clarity, Spec §Assumptions]
- [x] CHK009 Are "bindable" and "unbindable" defined, with a closed list of reason codes? [Clarity, Spec §FR-003, data-model]
- [x] CHK010 Is "duplicate" defined by a record identity and is "conflicting" defined by field comparison? [Clarity, Spec §FR-002]
- [x] CHK011 Are the shipped default caps, the share bounds and the RT-C12-1 verdict thresholds stated numerically? [Clarity, Spec §FR-007, Plan §Design 6]
- [x] CHK012 Is the attribute rule (what counts as `text` versus `hint`) written down precisely enough to reproduce? [Clarity, Spec §FR-009, Plan §Design 7]
- [x] CHK013 Is the holdout hash basis (LF-normalised bytes) stated? [Clarity, Spec §US3, Edge Cases]

## Consistency

- [x] CHK014 Do the requirements agree with the five Clarifications (single reader, rule-based attributes, holdout not sealed, A4 kept, offline)? [Consistency, Spec §Clarifications]
- [x] CHK015 Do the plan Assumptions (accepted plan, pairing, dates, exit codes) agree with the spec? [Consistency, Plan §Assumptions]
- [x] CHK016 Are the X8 counts quoted identically in spec, success criteria and plan (54, 55, 46, 28; 183; 0 mismatches)? [Consistency, Spec §SC-001]

## Error and exit-code semantics

- [x] CHK017 Are exit codes defined for success, a check difference and a refusal, without adding a studio CLI code? [Clarity, contracts/loader-cli.md, Plan §Assumptions]
- [x] CHK018 Is it specified that a refusal yields nothing (no partial record set)? [Completeness, Spec §US1 scenarios 4 and 6]

## Traceability

- [x] CHK019 Does every acceptance scenario map to one of the two named tests (governance.r6_corpus_loader, governance.r6_corpus_census)? [Traceability, Spec §FR-010, FR-011]
- [x] CHK020 Are the evidence files of the feature named (census path, evidence folder for test logs)? [Traceability, Plan §Summary, Constitution Check]

## Constraints

- [x] CHK021 Is the Qt-free core untouched and is the no-src/ boundary stated? [Constraint, Plan §Summary, Constitution Check]
- [x] CHK022 Are offline operation, 0 USD, no provider call and `python -I` required? [Constraint, Spec §FR-012]
- [x] CHK023 Are privacy rules stated (no credentials opened, no reply text, prompt text, request id or key in outputs)? [Constraint, Spec §FR-012, Plan §Technical Context]
- [x] CHK024 Is determinism of the census (no time stamp, stable ordering, line-ending rule) required? [Constraint, Spec §FR-006, Plan §Design 5]

## Notes

- Items are evaluated in the step 4.1 review against spec.md, plan.md and contracts.
