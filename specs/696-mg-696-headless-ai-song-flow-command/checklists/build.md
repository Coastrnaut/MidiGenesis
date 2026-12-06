# Build Requirements Quality Checklist: Headless AI song flow command

**Purpose**: requirements quality of MG-696 before tasks and implementation (reviewer: slot-2 agent)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all five `--until` values and the default named? [Completeness, Spec §FR-001]
- [x] CHK002 Is what each step records (brief hash, plan attempt, generation plan hash, revision) specified? [Completeness, Spec §FR-004]
- [x] CHK003 Are the exit codes for every brief failure (missing, not JSON, out of range) defined? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the status command's output and its read-only nature specified? [Completeness, Spec §FR-009]
- [x] CHK005 Are the coverage map, catalog and action audit updates required? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK006 Is "the same plan text and revision content hash as the studio flow" defined by which calls and inputs (brief, mock script, seed)? [Clarity, Spec §SC-001, Plan §Design 9]
- [x] CHK007 Is the difference between plan adoption (generate) and approval (approve, `--approve`) stated without contradiction? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK008 Is the draft branch named deterministically? [Clarity, Plan §Design 1]
- [x] CHK009 Is "fallback stated" defined as concrete result fields? [Clarity, Spec §FR-006, Data model]

## Requirement Consistency

- [x] CHK010 Do the exit codes in the spec, the contract and the MG-685 rules agree (7 unavailable/uncertain, 8 consent, 9 budget, 10 failure)? [Consistency, Contract]
- [x] CHK011 Does the offline default (no provider object, fallback.used false) agree between US2, FR-007 and the data model? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK012 Are resume-after-stop and the uncertain-request path specified, including no resend? [Coverage, Spec §US3, FR-008]
- [x] CHK013 Are each mock failure kind (timeout, refusal, malformed, uncertain) covered by an acceptance scenario? [Coverage, Spec §US2-2]
- [x] CHK014 Is behaviour for `--input` and `--dry-run` (nothing persists) stated? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [x] CHK015 Are zero outbound connections, 0 USD and no provider switch stated as requirements? [Security, Spec §FR-007]
- [x] CHK016 Is the Qt-free constraint and the unchanged GUI page stated? [Constraint, Spec §FR-010]
- [x] CHK017 Are the evidence tests named for each success criterion? [Traceability, Spec §SC-001..004]

## Dependencies and Assumptions

- [x] CHK018 Is the MG-685 dependency (provider resolution, consent, budget) and the pipelined order stated? [Dependency, Spec §Assumptions, Plan §Summary]
- [x] CHK019 Are the generation entry points fixed (no "exact entry points later" left open)? [Assumption, Spec §Assumptions, Plan §Design 5]
