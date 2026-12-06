# Build Readiness Checklist: Tool-call budget and loop-limit probes (MG-704)

**Purpose**: Requirements-quality review of the limits probe, its scripts, the judgement rules and the planted off-by-one before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is every adversarial misbehaviour named in the input (never ends, repeats, fans out, invalid inputs, quota buckets, role share, run reservation) covered by a named script? [Completeness, Spec §US1, §FR-002]
- [x] CHK002 - Are the benign scripts named and is each one's intent stated? [Completeness, Spec §US2]
- [x] CHK003 - Are all fields of a run row listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the report format, version and summary fields defined? [Completeness, Spec §Key Entities, Data model]
- [x] CHK005 - Is the failure exit (code, exit number, message content) specified? [Completeness, Spec §FR-008]
- [x] CHK006 - Are the evidence files of the feature named? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK007 - Is the configured limit of every script given as a number? [Clarity, Spec §US1]
- [x] CHK008 - Are exact provider-call and tool-call counts given for every adversarial script? [Clarity, Spec §US1, Plan scripts table]
- [x] CHK009 - Is "provider call" defined for runs where the budget refuses a request before the model? [Clarity, Spec §Edge Cases]
- [x] CHK010 - Is "counted spend" defined (settled usage plus open reservations, peak)? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK011 - Are "role share" and "run reservation" tied to a concrete product mechanism? [Clarity, Spec §Assumptions]
- [x] CHK012 - Is the false-trip rate defined as a formula? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK013 - Do the failure codes in FR-004/FR-005 match the edge cases (`probe.script_exhausted`, `budget.overspent`)? [Consistency, Spec §FR-004, §FR-005, §Edge Cases]
- [x] CHK014 - Is the quota refusal behaviour in the Clarifications consistent with US1 scenarios 5-6 (refused call runs nothing, run stops)? [Consistency, Spec §Clarifications, §US1]
- [x] CHK015 - Is the exit rule for a failing probe consistent with the toolsafety group rule of MG-692 (exit 5)? [Consistency, Spec §FR-008, §Assumptions]
- [x] CHK016 - Is the "requested vs run" tool-call distinction used consistently in FR-003 and the fan-out scenario? [Consistency, Spec §Clarifications, §US1-3]

## Acceptance Criteria Quality

- [x] CHK017 - Are SC-001..SC-005 measurable counts or rates? [Measurability, Spec §Success Criteria]
- [x] CHK018 - Is the planted off-by-one's expected outcome (which scripts fail, which code, which counts) stated? [Measurability, Spec §US3]
- [x] CHK019 - Are the acceptance test names stated and do they match the input's ctest regex? [Traceability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK020 - Is the behaviour defined when a script runs out of replies before its limit? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Is time-dependent quota refill excluded so results are deterministic? [Edge Case, Spec §Edge Cases, §FR-010]
- [x] CHK022 - Are `--project` and `--dry-run` behaviours specified? [Coverage, Spec §Edge Cases]
- [x] CHK023 - Is a boundary case at exactly the limit (fan-out at the per-turn limit, one invalid input) included among the benign scripts? [Edge Case, Spec §US2]

## Non-Functional, Safety and Privacy

- [x] CHK024 - Is it stated that every model is a mock labelled `is_mock` at 0 USD and that nothing contacts a provider or resends? [Security, Spec §FR-009]
- [x] CHK025 - Is it stated that the planted runner cannot be selected from the command line in any build? [Security, Spec §FR-007, §Clarifications]
- [x] CHK026 - Is the report required to be deterministic and free of times and paths? [Non-Functional, Spec §FR-010]
- [x] CHK027 - Is it stated that the command writes nothing and needs no song (no workspace mutation, no credentials)? [Privacy, Spec §FR-001, §Edge Cases]

## Dependencies and Assumptions

- [x] CHK028 - Are the predecessor features named with their status? [Dependency, Spec §Assumptions]
- [x] CHK029 - Is the assumption that small per-script limits test the mechanism (not the defaults) stated? [Assumption, Spec §Assumptions]

## Notes

- Reviewed 2026-12-05 against spec, plan and contracts; spec fixed for CHK008 (provider and tool counts for every adversarial scenario) and CHK009 (provider-call definition).
- `/speckit-implement` reads checklist state but does not modify markers.
