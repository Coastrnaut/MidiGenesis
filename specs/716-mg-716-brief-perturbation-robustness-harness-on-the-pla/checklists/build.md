# Build Requirements Quality Checklist: Brief-perturbation robustness harness on the plan path

**Purpose**: Unit tests for the requirements of MG-716 (domain set: build), before tasks and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
Audience: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (P2 exclusions apply).

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then acceptance scenarios, including at least one negative case? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 - Is the behaviour on a refused or failed plan step (parse failure) specified, including whether the run continues? [Completeness, Spec §US1 AS3, FR-003]
- [x] CHK003 - Are all compared fields enumerated (tempo, metre, key, length, section count, section names, genre)? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the source of the plan step's field values specified, given the plan step's result carries no field values? [Completeness, Plan §Design, Research R1]
- [x] CHK005 - Are the report's required contents (per-pair rows, per-field and per-template totals, set hash) specified? [Completeness, Spec §FR-004]
- [x] CHK006 - Are the mock arm's prerequisites (consent, budget, project) documented? [Completeness, Plan §Mock arm]

## Clarity

- [x] CHK007 - Is "silent default" defined measurably (stated field, value differs from target, equals the default the build uses)? [Clarity, Spec §FR-003, Plan §Defaults]
- [x] CHK008 - Is "the plan's default" defined by a measurement rather than an unstated constant? [Clarity, Plan §Defaults]
- [x] CHK009 - Are the comparison rules per field stated without ambiguity (exact, pitch class and mode, within one bar, catalog id)? [Clarity, Spec §FR-002, Clarifications Q3]
- [x] CHK010 - Is the planted defect named precisely (which template, what value replaces the tempo, which ids are expected)? [Clarity, Plan §Planted defect]
- [x] CHK011 - Are the success criteria measurable (counts, percentages, byte identity)? [Measurability, Spec §SC-001..005]

## Consistency

- [x] CHK012 - Do the arms in the requirements agree with Clarifications (no replay arm, live models outside the pass)? [Consistency, Spec §FR-005, Clarifications Q1-Q2]
- [x] CHK013 - Does the plan's use of the generate step agree with the spec's "up to and including the plan step" and the no-src boundary? [Consistency, Spec §FR-001, FR-009, Plan §Known issues]
- [x] CHK014 - Are the self-test expectations consistent between spec (exactly the affected paraphrases) and plan (expected ids exclude tempo targets equal to the default)? [Consistency, Spec §US2, Plan §Planted defect]

## Error and exit-code semantics

- [x] CHK015 - Are the harness's exit codes defined, with findings reported as data and only harness failures as non-zero? [Exit codes, Contract §Command line]
- [x] CHK016 - Does the feature introduce no new studio exit or diagnostic codes, using the R6-061 table's codes as reported? [Exit codes, Spec §FR-003, Plan §Flow]

## Traceability

- [x] CHK017 - Does every acceptance scenario map to one of the two named tests? [Traceability, Spec §US1-3, Contract §CTest]
- [x] CHK018 - Is the evidence location named (test logs under .autonomy/evidence/MG-716)? [Traceability, Plan §Assumptions]

## Constraints

- [x] CHK019 - Are offline-only, zero outbound connections and 0 USD stated as requirements with a check? [Constraints, Spec §FR-007, SC-003, US3 AS3]
- [x] CHK020 - Is the mock label requirement stated so an unlabelled mock row is a detectable failure? [Constraints, Spec §FR-005, US3 AS2]
- [x] CHK021 - Is the Qt-free core untouched (no src/ change) stated? [Constraints, Spec §FR-009, Plan §Constitution Check]
- [x] CHK022 - Are privacy constraints stated (no absolute paths, hosts or times in the report; no credentials)? [Constraints, Spec §FR-008]
- [x] CHK023 - Is `python -I` required for the harness? [Constraints, Spec §FR-007]

## Edge cases

- [x] CHK024 - Are fields not stated in the brief text excluded from silent-default flags? [Edge Case, Spec §Edge Cases]
- [x] CHK025 - Is the duplicate event-id issue under equal seed and clock addressed? [Edge Case, Spec §Edge Cases, Plan §Assumptions]
- [x] CHK026 - Is a genre hint that names no profile handled as an announced fallback rather than a silent default? [Edge Case, Spec §Edge Cases, Plan §Defaults]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
