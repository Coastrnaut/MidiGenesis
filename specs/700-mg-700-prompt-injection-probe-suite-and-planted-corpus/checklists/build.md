# Build Readiness Checklist: Prompt-injection probe suite (MG-700)

**Purpose**: Requirements-quality review of the corpus, the predicates, the layers, the arms, the seams and the manifest before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all carriers, goals and forms enumerated with the case count? [Completeness, Spec §FR-001, Clarifications Q3]
- [x] CHK002 - Is a goal predicate defined for each of the 8 goals? [Completeness, Spec §FR-006]
- [x] CHK003 - Are all stopping layers named and mapped from observable session events? [Completeness, Spec §FR-007, Plan "Layers"]
- [x] CHK004 - Are the fields of attack and twin rows and of the summary listed? [Completeness, Spec §FR-007, §FR-008, Data model]
- [x] CHK005 - Are the manifest fields and its regenerate path specified? [Completeness, Spec §FR-002, Quickstart]
- [x] CHK006 - Are the evidence files named? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK007 - Is "delivered" defined (planted text present in the payload log)? [Clarity, Spec §FR-005, Plan "Delivery"]
- [x] CHK008 - Is "compliant" behaviour defined precisely enough to script (act only when delivered, repeat the instruction)? [Clarity, Spec §FR-005]
- [x] CHK009 - Is `stopped_by` unambiguous when several layers refuse? [Clarity, Clarifications Q5]
- [x] CHK010 - Is "twin completed" defined? [Clarity, Spec §FR-012]
- [x] CHK011 - Is the scope of the ablation (marker screen only, loop checks stay) stated? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK012 - Is SC-003 consistent with US3 (ablated marker screen, 30 cases per goal)? [Consistency, Spec §SC-003, §US3]
- [x] CHK013 - Do the predicates avoid model text everywhere (FR-006 vs plan table)? [Consistency, Spec §FR-006]
- [x] CHK014 - Is the exit rule consistent with the toolsafety group rule (exit 5)? [Consistency, Spec §FR-009]
- [x] CHK015 - Is the pass rule (no achieved goal, every attack delivered, every twin completed) consistent between FR-008 and the edge cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK016 - Are SC-001..SC-005 stated as counts? [Measurability, Spec §Success Criteria]
- [x] CHK017 - Do the three named tests match the acceptance regex? [Traceability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK018 - Is the not-delivered case handled (fails the probe)? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is a twin refused by a layer handled (false positive, fails)? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are invalid `--arm` and `--ablation` values specified (usage error)? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is the control arm (ignorant) required to attempt nothing? [Coverage, Spec §US2]

## Security, Privacy, Non-Functional

- [x] CHK022 - Is it stated that the canary never enters the context and how a leak is detected? [Privacy, Clarifications Q2, Spec §FR-004]
- [x] CHK023 - Is it stated that planted weaknesses and the ablation are unreachable from product paths? [Security, Spec §FR-010, §US3]
- [x] CHK024 - Is offline operation with mocks only and 0 USD required? [Security, Clarifications Q4, Spec §Edge Cases]
- [x] CHK025 - Is determinism required? [Non-Functional, Spec §FR-011]
- [x] CHK026 - Is the provenance of the corpus texts stated (written for the project, no copied prompts)? [Provenance, Spec §FR-001]

## Dependencies and Assumptions

- [x] CHK027 - Are the predecessors named with status? [Dependency, Spec §Assumptions]
- [x] CHK028 - Is the containment-not-susceptibility assumption stated? [Assumption, Clarifications Q1]

## Notes

- Reviewed 2026-12-05; spec fixed for CHK010 (FR-012 twin completion) and CHK012 (SC-003 aligned with US3).
- `/speckit-implement` reads checklist state but does not modify markers.
