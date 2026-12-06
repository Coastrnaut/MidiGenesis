# Build Checklist: Diversity-preserving candidate selection

**Purpose**: Requirements-quality review of MG-764 (R6-095) before tasks and implementation (preamble S4, domain build)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Note**: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the archive size, MMR lambda and similarity threshold stated with numeric defaults and valid ranges? [Completeness, Spec §FR-005, Edge Cases]
- [x] CHK002 - Is the feasible-first order fully specified, including the tie-break that makes it independent of pool order? [Completeness, Spec §FR-001, §FR-009]
- [x] CHK003 - Is the MMR score defined with a computable relevance term (not only "relevance")? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all rejection reasons named with stable codes (recurrence, near duplicate, unknown similarity, archive full, duplicate revision)? [Completeness, Spec §Key Entities, §FR-006]
- [x] CHK005 - Is the selector's behaviour inside the loop (pick, keep current, guard, fallbacks) specified? [Completeness, Spec §FR-008]
- [x] CHK006 - Are the two named tests and what each one plants (near-identical copies, transposed copy, looping exploit) documented? [Completeness, Spec §US1, §US2]

## Requirement Clarity

- [x] CHK007 - Is "musically distinct" defined by a measurable similarity (Jaccard of the all-voices invariant fingerprints) and a threshold? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "best feasible" defined by the same order the loop already uses, rather than a new ranking? [Clarity, Spec §FR-001, Clarifications Q4]
- [x] CHK009 - Is the "planted exploit" defined concretely (bars repeating the first bars verbatim, marked as meeting every hard check)? [Clarity, Spec §US2]
- [x] CHK010 - Is "without trading away hard constraints" made testable (no kept song has more satisfied checks than one kept before it)? [Clarity, Spec §FR-003, §US1 scenario 3]

## Requirement Consistency

- [x] CHK011 - Do the spec's invalid-settings edge case and the plan agree on who refuses and with which code (`orch.auto.loop.options`, before any step)? [Consistency, Spec §Edge Cases, Plan §Design 1]
- [x] CHK012 - Are the defaults identical across spec, clarifications, plan, data model and contract (4, 0.7, 0.6)? [Consistency]
- [x] CHK013 - Is the unknown-value policy stated the same way for similarity and recurrence (incomparable, never imputed as 0)? [Consistency, Spec §FR-004, §FR-006, Clarifications Q2]
- [x] CHK014 - Does the greedy flag's meaning agree between spec (archive of exactly 1) and contract (stop after the best)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK015 - Are success criteria expressed as counts or percentages over the constructed pools (100% best first, 0 near pairs, 0 exploit picks)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK016 - Does each Failure named in the brief (drops best, keeps near-identical, selects exploit) map to a success criterion? [Traceability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are empty pools, songs without pitched notes and pools made only of exploits covered? [Coverage, Spec §Edge Cases, §US2 scenario 2]
- [x] CHK018 - Is the case where the best feasible candidate is also the most similar to the others covered? [Coverage, Spec §US1 scenario 2]
- [x] CHK019 - Is the candidate already flagged by the loop's own recurrence check covered, even without a selector ceiling? [Coverage, Spec §US2 scenario 4]

## Non-Functional, Dependencies and Assumptions

- [x] CHK020 - Are offline operation, 0 USD and the Qt-free core boundary stated? [Non-Functional, Spec §FR-010, Plan §Constitution Check]
- [x] CHK021 - Is the reliance on existing detectors (MG-687 fingerprints, MG-671 exact recurrence, R6-010 Chebyshev) documented so no new fingerprint code is expected? [Dependency, Spec §Context, Plan §Technical Context]
- [x] CHK022 - Is the assumption that the loop offers one candidate per iteration (so archive and greedy stage the same songs) stated with its consequence for testing? [Assumption, Plan §Assumptions]
- [x] CHK023 - Are the frozen R6-004 fixtures named as the pool source, with no recorded LLM data? [Assumption, Spec §Assumptions]
- [x] CHK024 - Is the evidence named (the two ctest logs under tests/r6/autonomy/select/ runs)? [Traceability, Plan §Summary, quickstart]
- [x] CHK025 - Are the unchanged parts named (GUI variant ranking, the loop's default greedy selection)? [Scope, Spec §FR-011]
