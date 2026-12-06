# Build Requirements Quality Checklist: Located repair and resample strategies for the loop

**Purpose**: Requirement-quality review (build domain set) before tasks; audience: the feature agent and the lead at merge; depth: merge gate
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios including a negative case? [Completeness, Spec §User Stories]
- [x] CHK002 - Are both arms defined with what each re-realises and with which seed? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the constraint kinds and their distance defined, including when a constraint counts as satisfied? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the per-round record fields enumerated? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the arm-level refusal (track not playing / no engine) and round-level refusals specified? [Completeness, Spec §Edge Cases]

## Clarity

- [x] CHK006 - Is "matched evaluation budget" defined (what one evaluation is, whether refused rounds count)? [Clarity, Spec §Clarifications, FR-004]
- [x] CHK007 - Is "outside the located span" defined precisely (other tracks and the track outside the bar range)? [Clarity, Spec §User Story 2]
- [x] CHK008 - Is the acceptance rule for the current best (lower distance, gate passed, ties) stated? [Clarity, Spec §FR-005]
- [x] CHK009 - Is the round limit range and its refusal stated? [Clarity, Spec §FR-001, User Story 1]

## Consistency

- [x] CHK010 - Do the Clarifications (round limit, offline, evaluation definition, no self-critique) agree with FR-001, FR-004 and FR-008? [Consistency]
- [x] CHK011 - Do stop-on-satisfied and the matched-budget comparison agree (unused rounds reported, budget = round limit)? [Consistency, Spec §User Story 1 scenario 4, FR-006]

## Error semantics

- [x] CHK012 - Is the comparison refusal for different budgets or cases specified? [Spec §FR-006]
- [x] CHK013 - Is it stated that no compiler, engine or transaction behaviour changes? [Spec §FR-008]

## Traceability

- [x] CHK014 - Does every acceptance scenario map to the named test core.r6_revision_arms? [Traceability, Spec §Ledger scope]
- [x] CHK015 - Are the scripted cases and their briefs named (source songs and sidecars)? [Traceability, Plan §Assumptions]

## Constraints

- [x] CHK016 - Are the Qt-free core, offline 0 USD and determinism constraints stated? [Spec §FR-008, SC-004]
- [x] CHK017 - Is the dependency on the MG-674 re-check gate stated with what it compares against? [Dependency, Spec §User Story 3, Plan §Assumptions]
- [x] CHK018 - Is committed evidence free of private data (no user paths, credentials)? [Gap]
