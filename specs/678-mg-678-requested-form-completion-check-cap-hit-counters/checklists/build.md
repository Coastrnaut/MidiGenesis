# Build Requirements Quality Checklist: Requested-form completion check, cap-hit counters and retry alignment

**Purpose**: Merge-gate review of the requirement quality of MG-678 (R6-045), build domain set
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Audience: the autonomous feature agent and the lead at merge. Depth: merge gate. Out of scope per preamble P2.

## Requirement Completeness

- [x] CHK001 - Is every cap dimension that can be counted (requests, input/output/total tokens, cost, duration) listed, and is it stated which of them the plan precheck covers? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 - Are refused and approved cap hits both specified with a Given/When/Then scenario? [Completeness, Spec §US1]
- [x] CHK003 - Are the requested-form outcomes (`complete`, `incomplete`, `not_checked`) and field statuses (`delivered`, `missing`, `not_stated`) all defined? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "role's share" defined as a formula (ceil(remaining / roles) per limited dimension; remaining / roles for cost) rather than "fair share"? [Clarity, Spec §FR-003, §Assumptions]
- [x] CHK005 - Is "call class" defined and distinguished from the audit's provider class? [Clarity, Spec §Assumptions]
- [x] CHK006 - Are the form tolerances quantified (length within one bar, tempo within 0.5 BPM, sections by count and bars)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "normally ended" defined, including who decides it? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Do the Clarifications (no auto-resend for uncertain requests; offline only) agree with FR-006 and FR-007 and the plan's "no retry change"? [Consistency]
- [x] CHK009 - Does the edge case "two caps crossed count one hit each" agree with FR-001 and the plan's preflight rule? [Consistency, Spec §Edge Cases]

## Error and Exit-Code Semantics

- [x] CHK010 - Are the error codes (`budget.plan_over_share`, `budget.plan_invalid`) named with their message form, and is it stated that no CLI exit code is added? [Error semantics, Spec §FR-003, §FR-007]

## Traceability

- [x] CHK011 - Does each user story map to one named test and is the evidence location named? [Traceability, Spec §Assumptions]
- [x] CHK012 - Is the retry regression traced to the merged change (dde52f17) with the exact failure kinds it pins? [Traceability, Spec §FR-006, §US1]

## Constraints

- [x] CHK013 - Are Qt-free core, mock-only offline tests, 0 USD and report privacy (labels, numbers, field values only) stated? [Constraints, Spec §FR-007]

## Edge Case Coverage

- [x] CHK014 - Are zero-call plans, roles < 1, unlimited dimensions, pace waits, prior usage shrinking the share and extra delivered sections addressed? [Edge Case, Spec §Edge Cases, §US2]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
