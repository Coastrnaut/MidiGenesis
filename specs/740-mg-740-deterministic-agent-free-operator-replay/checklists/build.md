# Build Requirements Quality Checklist: Deterministic agent-free operator replay

**Purpose**: Unit tests for the requirements of MG-740 (domain set: build), before tasks and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
Audience: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (P2 exclusions apply).

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios including negative cases (broken chain, other build, planted steps)? [Completeness, Spec §US1-3]
- [x] CHK002 - Are all compared per-step fields enumerated, with their comparison order for "first differing field"? [Completeness, Spec §FR-005, Plan §Summary 5]
- [x] CHK003 - Is the content of the volatile list specified (record fields, JSON keys, path anchors) and where it lives? [Completeness, Spec §FR-006, Plan §Volatile list]
- [x] CHK004 - Is the treatment of rejected requests specified, including those whose argv was withheld as secret-like? [Completeness, Spec §FR-008, Plan §Summary 7]
- [x] CHK005 - Is the studio script step check (`studio replay`) specified, including when it applies? [Completeness, Spec §FR-007, Plan §Summary 6]
- [x] CHK006 - Are the report's fields defined (steps, rejections, inputs, outcome, cross_build, identity_evidence)? [Completeness, Data model]

## Clarity

- [x] CHK007 - Is "build identity" defined by named fields, with the binary sha256 excluded? [Clarity, Spec §FR-002, Clarifications Q2]
- [x] CHK008 - Is "identity evidence" defined unambiguously (outcome replayed and same build)? [Clarity, Spec §FR-009]
- [x] CHK009 - Are the planted nondeterministic step and the planted edited fixture described precisely enough to reproduce? [Clarity, Spec §US2, Plan §Assumptions]
- [x] CHK010 - Is "fresh directory" defined (new or empty; default location; what is copied in)? [Clarity, Spec §FR-003, Plan §Summary 3]
- [x] CHK011 - Are success criteria measurable (100% identical steps, 100% planted defects reported, 3 tests)? [Measurability, Spec §SC-001..004]

## Consistency

- [x] CHK012 - Do outcome names and diagnostic codes agree across spec, plan, contract and the MG-737 schema (replayed, replay_mismatch, op.replay.*)? [Consistency, Spec §FR-009, Edge Cases, Contract]
- [x] CHK013 - Do the spec's edge cases about appending replay records agree with "never rewrites a recorded record"? [Consistency, Spec §Edge Cases, Plan §Summary 9]
- [x] CHK014 - Is the volatile list consistent between Clarifications Q1 and the plan's list (the prompt's categories all present)? [Consistency, Clarifications Q1, Plan §Volatile list]

## Error and exit-code semantics

- [x] CHK015 - Are refusals mapped to R6-061 exit codes (3 no session, 7 unverified/build/fresh) and mismatches kept as verdicts with exit 0? [Exit codes, Contract]
- [x] CHK016 - Is the per-step refusal of a non-recorded provider specified as a reported mismatch rather than a silent skip? [Exit codes, Spec §US3 AS1]

## Traceability

- [x] CHK017 - Does every acceptance scenario map to one of the three named tests? [Traceability, Spec §US1-3, Contract]
- [x] CHK018 - Is the evidence named (cli.r6_operator_replay report and test logs under .autonomy/evidence/MG-740)? [Traceability, Plan, Contract]

## Constraints

- [x] CHK019 - Are offline, zero outbound connections and 0 USD stated with the provider census as the check? [Constraints, Spec §FR-010]
- [x] CHK020 - Is no-automatic-resend stated (each step executed once, never retried)? [Constraints, Spec §FR-004, Plan §Constitution Check]
- [x] CHK021 - Are privacy rules stated (anchored paths, no secret-like argv kept, no credentials)? [Constraints, Plan §Constitution Check, Summary 7]
- [x] CHK022 - Is the no-src/ boundary and Qt-free core stated? [Constraints, Spec §FR-011]

## Edge cases and dependencies

- [x] CHK023 - Are empty transcripts, version 0 transcripts, crashed or timed-out recorded steps and missing output files addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK024 - Is the dependency on MG-737's contracts and its merge before implement documented? [Dependency, Plan §Assumptions]
- [x] CHK025 - Is the behaviour for sessions recorded before MG-740 (no blobs, no rejected sidecar) documented? [Edge Case, Plan §Known issues]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
