# Build Requirements Quality Checklist: Boundary-aware transition engine

**Purpose**: Unit tests for the requirements of MG-766 (build domain set: completeness, clarity, consistency, error and exit-code semantics, traceability, constraints)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/boundary-transition.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the implementation is done. Audience: the autonomous feature agent and the lead at merge; depth: merge gate.

## Requirement Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §US1-US3]
- [x] CHK002 Are the engines that count as the transition family named or defined by a checkable rule? [Completeness, Spec §US1, Key Entities]
- [x] CHK003 Is the behaviour defined for both pitched and drum/percussion transition roles? [Completeness, Spec §FR-003, FR-004]
- [x] CHK004 Is the behaviour defined for the last section, an unknown form position and an empty window? [Completeness, Spec §FR-002, FR-008]
- [x] CHK005 Is the interaction with the MG-760 melody close specified for a transition engine on a lead track? [Completeness, Spec §FR-007]
- [x] CHK006 Is the interaction with a declared cadence at the boundary (MG-673 shaping) specified? [Completeness, Spec §US1-2, FR-003]
- [x] CHK007 Are the by-construction seam labels for this arm listed with where they are published? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK008 Are "boundary", "window", "arrival root" and "approach tone" defined precisely enough to compute? [Clarity, Spec §FR-002, FR-003, Key Entities]
- [x] CHK009 Are tie-breaking rules stated for choosing the last note and the candidate pitch? [Clarity, Spec §FR-003]
- [x] CHK010 Is "fill ramp" stated as a measurable rule (ordering, comparison, what may change)? [Clarity, Spec §FR-004]
- [x] CHK011 Are success criteria measurable with counts or percentages and named seeds? [Clarity, Spec §SC-001-SC-005]
- [x] CHK012 Is "held-out measure" defined by an explicit list rather than by description only? [Clarity, Spec §FR-009, Plan §Design 4]

## Requirement Consistency

- [x] CHK013 Do the Clarifications answers agree with the FRs and plan Assumptions (opt-in, one family, offline, pickup over close, labels)? [Consistency, Spec §Clarifications]
- [x] CHK014 Is the cue the step may read stated the same way in spec FR-005, plan Design 2 and research R5? [Consistency]
- [x] CHK015 Do the named tests agree across spec, plan traceability and quickstart (including the third governance test)? [Consistency, Plan §Traceability]
- [x] CHK016 Is the flag described as MG-760's flag with no new value in spec, plan and contract alike? [Consistency, Spec §FR-001, Contract]

## Error and Exit-Code Semantics

- [x] CHK017 Is it stated that no new diagnostic, error code or exit code is introduced, and that the unknown-value case keeps MG-760's exit 2? [Error semantics, Spec §FR-008, US2-4]
- [x] CHK018 Is the outcome of an unplaceable pickup or fill defined as "unchanged, compile succeeds" rather than a failure? [Error semantics, Spec §FR-008]

## Traceability

- [x] CHK019 Does every acceptance scenario map to a named test and an evidence file? [Traceability, Plan §Traceability]
- [x] CHK020 Are the fixtures and seeds fixed before implementation (R6-004 songs, planted songs, seeds 1-3)? [Traceability, Plan §Fixtures]
- [x] CHK021 Is the merge-order dependency (after MG-885 and MG-760) recorded? [Dependency, Spec §Ledger scope, Plan §Assumptions]

## Constraints

- [x] CHK022 Are the Qt-free core, offline default, 0 USD and no-credential constraints stated? [Constraints, Spec §FR-013, Plan §Constitution]
- [x] CHK023 Is the ban on changing the frozen seam files stated, with the owner-only escalation? [Constraints, Spec §FR-012]
- [x] CHK024 Is the disjointness of the rule set from the E29 guard set stated as a testable requirement? [Constraints, Spec §FR-010, US3-4]
- [x] CHK025 Is determinism stated as "no random draws and no note added or removed", so other cells and tracks stay byte-identical? [Constraints, Spec §FR-005]

## Notes

- Step 4.1 review (2026-12-06): 25/25 met after fixes: US1-1 limited to placeable, non-cadence windows; approach tone defined as the nearest scale pitch class (US1-2, FR-003, story text agree); US1-7 restated as testable per-track rules (no reference to an unbuildable 'without this feature' output); FR-013 names no provider, credentials or personal data; plan fixes seeds 1-3 for the planted songs.
