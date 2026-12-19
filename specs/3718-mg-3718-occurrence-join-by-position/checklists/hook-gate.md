# Hook Gate and Position Join Checklist: MG-3718

**Purpose**: Requirements-quality review of the by-position join and the measured hook gate before implementation sign-off
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text sound; it does not mean implementation is complete.
Reviewed autonomously by the feature agent against spec.md, plan.md and contracts/ (lead's standing instruction).

## Requirement Completeness

- [x] CHK001 Is the position key (lane, onset, duration) and its tolerance stated as a number? [Completeness, Spec §FR-002]
- [x] CHK002 Are all join output fields, including the null trace and the occurrence id format, listed? [Completeness, Spec §FR-001]
- [x] CHK003 Are both hook definition sources (plan key and lock file) specified with their exact shapes? [Completeness, Spec §FR-005]
- [x] CHK004 Is the result with no record and no definition specified, including its detail text? [Completeness, Spec §FR-006]
- [x] CHK005 Is the precedence between `--hook-check` and a hook definition stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is "same position" defined without ambiguity for ties (order of tie breaks)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "broken hook" defined (missing or another pitch; velocity ignored)? [Clarity, Spec §Clarifications]
- [x] CHK008 Is "v1's own sidecar" defined precisely enough to reproduce its sha256? [Clarity, Spec §Clarifications]
- [x] CHK009 Is the treatment of a length change beyond the tolerance stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 Do the acceptance counts (8 added, 4 removed) agree between US1/AC1 and SC-001? [Consistency, Spec §SC-001]
- [x] CHK011 Is the editGates exception consistent between FR-008, the Clarifications and the plan? [Consistency, Spec §FR-008]
- [x] CHK012 Does the join tolerance agree with the locked rules' onset tolerance (0.125 quarter)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK013 Does each FR map to a measurable success criterion or acceptance scenario? [Measurability, Spec §SC-001..005]
- [x] CHK014 Are the three research-16a cases (broken, intact, none) each an explicit criterion? [Measurability, Spec §SC-002]
- [x] CHK015 Are exit codes specified for success, refusal and usage errors? [Measurability, Spec §US1/AC3, contracts]

## Scenario and Edge Case Coverage

- [x] CHK016 Are refusals defined for a wrong MIDI file, a missing sidecar row and a malformed plan hook? [Coverage, Spec §Edge Cases]
- [x] CHK017 Are hook ids that are unknown, repeated or outside the lead lane addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is a MIDI (non-chart) v1 with a hook definition addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is a lock over another file's sidecar addressed? [Edge Case, Spec §Clarifications]

## Non-Functional, Dependencies and Governance

- [x] CHK020 Is determinism (identical bytes on repeat) required? [Non-Functional, Spec §SC-005]
- [x] CHK021 Are offline operation and write behaviour (only `--out`, refuse existing) stated? [Non-Functional, Spec §Assumptions]
- [x] CHK022 Is the owner-approval requirement for the behaviour change recorded? [Governance, Spec §Status, §Assumptions]
- [x] CHK023 Are the evidence artifacts (named tests, binary folder) named? [Traceability, Spec §Assumptions]
- [x] CHK024 Is the dependency on MG-3687 locks and MG-3677 sidecars stated? [Dependency, Spec §Background]

## Notes

- Fixed during review: Assumptions gained the offline/write rule (CHK021) and the evidence list (CHK023).
- `/speckit-implement` reads these markers but does not change them.
