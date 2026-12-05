# Build Requirements Quality Checklist: Provider, consent and budget commands

**Purpose**: Unit tests for the requirements of MG-685 (build domain set: completeness, clarity, consistency, exit-code semantics, traceability, constraints)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that implementation is done.

## Requirement Completeness

- [x] CHK001 Does every command of FR-001 have at least one Given/When/Then scenario, negative cases included? [Completeness, Spec §FR-001]
- [x] CHK002 Are the four injected failures (timeout, refusal, malformed reply, uncertain delivery) each given a scenario with exit code, error code and terminal state? [Completeness, Spec §US4]
- [x] CHK003 Are the requirements for the offline default stated (no provider object, no consent, no budget, the result fields)? [Completeness, Spec §FR-002]
- [x] CHK004 Is the content of the provider run manifest defined field by field? [Completeness, Spec §FR-012, data-model.md]
- [x] CHK005 Are the budget commands' inputs (limits) and outputs (admitted/refused, usage, attempts by state) specified? [Completeness, Spec §FR-013]
- [x] CHK006 Is the mock script format defined, including how authored replies and the fault schedule are combined? [Completeness, data-model.md]

## Requirement Clarity

- [x] CHK007 Is "malformed reply" defined measurably? [Clarity, Spec §FR-010]
- [x] CHK008 Is "provider-capable catalogued command" defined so the census can enumerate it without judgement? [Clarity, Spec §US4, plan A3]
- [x] CHK009 Is "terminal state" defined (attempt state, delivery, provider calls)? [Clarity, Spec §FR-009]
- [x] CHK010 Is the consent scope set (mock, replay; local and cloud refused) explicit? [Clarity, Spec §US2]
- [x] CHK011 Is the default budget session label stated? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK012 Do the clarifications (consent in the workspace, exit 7 for claude/local, replay.diverged as exit 10) agree with the FRs and plan Assumptions? [Consistency, Spec §Clarifications, plan A1/A10]
- [x] CHK013 Is the stricter consent rule for mock and replay consistent across spec Assumptions, FR-007 and plan A2? [Consistency]
- [x] CHK014 Are the added verbs (`provider send`, `budget set`) beyond the plan entry's list justified in the plan and consistent with FR-001? [Consistency, plan A3/A4]
- [x] CHK015 Is the observation method of the census (out-of-process owner-pid table polling) consistent between spec, plan A8 and research R5? [Consistency]

## Error and Exit-Code Semantics

- [x] CHK016 Does every documented error map to an existing number of the R6-061 table, with no new numeric code? [Exit codes, contract]
- [x] CHK017 Is it stated that check verdicts (`budget check`) exit 0 with the verdict in result.outcome? [Exit codes, Spec §US3]
- [x] CHK018 Is the exit code for consent without `--i-agree` stated (2) and distinguished from consent-required (8)? [Exit codes, Spec §US2]
- [x] CHK019 Is the mapping of `studio.provider.unavailable_in_cli` to 7 (despite the `studio.provider.*` family being 10) stated explicitly? [Exit codes, plan A10]

## Scenario and Edge Case Coverage

- [x] CHK020 Are dry-run, an existing `--out` file, an exhausted replay audit, an encrypted audit and the Qt-free host covered? [Edge Case, Spec §Edge Cases]
- [x] CHK021 Are rate-limit and server-error faults covered (not retried, exit 10)? [Edge Case, Spec §Edge Cases]
- [x] CHK022 Is the behaviour defined when a budget session is missing? [Coverage, Spec §US3]

## Traceability

- [x] CHK023 Does every acceptance item map to one of the five named tests? [Traceability, Spec §SC-006]
- [x] CHK024 Is the evidence location (`.autonomy/evidence/MG-685/`) and the cli transcript named? [Traceability, Spec §Assumptions, plan Tests]

## Constraints

- [x] CHK025 Are the Qt-free library, offline default, 0 USD and no-credential rules stated as requirements? [Constraints, Spec §FR-014, plan Constitution Check]
- [x] CHK026 Are the no-resend, no-switch and no-fallback rules stated for every failure path, including uncertain delivery? [Constraints, Spec §FR-009]
- [x] CHK027 Is it stated that consent records and manifests hold no prompt text, credentials or paths? [Privacy, plan Constitution Check VII]
