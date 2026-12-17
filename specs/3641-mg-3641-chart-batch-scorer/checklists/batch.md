# Batch Scoring Requirements Quality Checklist: MG-3641

**Purpose**: Unit tests for the requirements of the batch scorer (CLI contract, byte identity, guard verdicts,
guard-first, errors, privacy and offline rules, timing)
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are all fields of the batch input (schema, dialect, weights, lead, original, candidates, id, source, midi) and their allowed forms specified? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Are all per-candidate parts named in AC-1 (v1 terms, chart_v2, E1 delta, eight guard verdicts) required by a functional requirement? [Completeness, Spec §FR-002, §FR-006, §FR-008]
- [x] CHK003 - Is the exact list of eight guards and their names fixed? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the source of the E1 values (which report, which side, which term key) defined? [Completeness, Spec §FR-003]
- [x] CHK005 - Are the report schemas named and versioned for both the scorer and the acceptance batch? [Completeness, Spec §FR-002, §FR-005]

## Requirement Clarity

- [x] CHK006 - Is "bit for bit" defined, including which field may differ and how objects are compared? [Clarity, Spec §US2, Clarifications]
- [x] CHK007 - Is the mapping from each guard's result to pass, fail, report_only, pending and not_measured defined without ambiguity? [Clarity, research R3, Spec §FR-006]
- [x] CHK008 - Is "the first refusing guard" defined by a fixed order and by which verdicts count as refusing? [Clarity, Spec §FR-007]
- [x] CHK009 - Is "one exe start" defined as a counted quantity and is the probe reader's start separated from it? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK010 - Is the assumed parent of a batch candidate stated, with the single-acceptance checks it leaves out? [Clarity, Spec §Assumptions, Clarifications]

## Requirement Consistency

- [x] CHK011 - Are exit codes consistent between the spec, the contract and the existing `suggest` behaviour? [Consistency, Spec §FR-001, §FR-004, contracts]
- [x] CHK012 - Is the host-program decision consistent with the ledger scope, with the deviation recorded and justified? [Consistency, Clarifications, plan Complexity Tracking]
- [x] CHK013 - Do the guard-first and score-all modes agree on how `refused_by` is reported? [Consistency, Spec §US3, §FR-007]

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-001..SC-005 each be checked by an automated test without human judgement? [Measurability, Spec §SC]
- [x] CHK015 - Is the timing requirement measurable with a stated comparison baseline? [Measurability, Spec §SC-004, research R4]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are per-candidate failures (stale hash, chart check failure, pair mismatch) separated from whole-batch refusals? [Coverage, Spec §FR-004, Edge Cases]
- [x] CHK017 - Are unknown E1 values, a candidate equal to O and a missing key map covered? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the case where guard-first refuses every candidate defined (scorer starts, report)? [Edge Case, Spec §FR-005]
- [x] CHK019 - Are batch size limits and duplicate ids defined? [Edge Case, Spec §US1 scenario 3]

## Non-Functional, Privacy and Dependencies

- [x] CHK020 - Are offline, no-provider and holdout-refusal rules stated for every input path? [Non-Functional, Spec §FR-010, §Edge Cases]
- [x] CHK021 - Is it stated that only dev fixtures are used and no private Music data is read or committed? [Privacy, Spec §Assumptions]
- [x] CHK022 - Is the rule that single-candidate outputs stay unchanged stated? [Non-Functional, Spec §FR-009, §SC-005]
- [x] CHK023 - Is the dependency on MG-3637 (chart_v2) and on the existing guard helpers documented? [Dependency, requirements.md, research R2]
- [x] CHK024 - Is the relation to MG-3640 (E1 as a blocking rule) bounded so this feature only reports E1? [Scope, Spec §FR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
