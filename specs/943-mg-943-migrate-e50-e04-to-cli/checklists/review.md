# Review Checklist: Migrate E50 and E04 to the CLI with their equivalence proofs (MG-943)

**Purpose**: Requirements-quality review of equivalence, pinned behaviours, failure paths, no-peek, mock-provider and
safety requirements before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are all ten common conditions of the equivalence checklist traced to requirements? [Completeness, Spec §FR-006..016]
- [ ] CHK002 - Is row O10 required with the old calls plus the declared E04 corpus calls, and are studio-written files covered by section 5.5? [Completeness, Spec §FR-007]
- [ ] CHK003 - Are B1 requirements complete, with the overridable constants of each entry named? [Completeness, Spec §FR-011, Clarifications]
- [ ] CHK004 - Is B2 required for both old tests? [Completeness, Spec §FR-012]
- [ ] CHK005 - Are the E50 pinned behaviours (four arms paired by item; mechanical repairer) and the E04 pinned behaviour (refused plantings) each required with their own test? [Completeness, Spec §US3, §FR-015]
- [ ] CHK006 - Is the equivalence report content listed, including the E04 pre-run-row gap? [Completeness, Spec §FR-014]

## Requirement Clarity

- [ ] CHK007 - Is the E04 pre-run-row gap stated unambiguously (what the migration ports, what it does not, who fixes the rest)? [Clarity, Clarifications, Spec §FR-005]
- [ ] CHK008 - Are the E50 seeding rules (example kind, unescaping, body extraction, candidate naming, first-error match) stated precisely enough to reproduce? [Clarity, Spec §FR-002, Plan research S1]
- [ ] CHK009 - Are the E04 negative-target rules stated with their arithmetic? [Clarity, Spec §FR-004]
- [ ] CHK010 - Is "within tolerance" tied to a named source with the exactly-equal fields listed? [Clarity, Clarifications]
- [ ] CHK011 - Is the only entry-local numeric routine (E04 mid-rank AUC) named and justified? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK012 - Are input classes consistent between stories, FR-013 and the rows (E50 S; E04 D, P), and is the exclusion of the R6-004 songs stated? [Consistency, Spec §US2, §FR-013]
- [ ] CHK013 - Is the one control check kept in the E04 step list consistent with FR-001's no-logic rule? [Consistency, Clarifications, Spec §FR-001]
- [ ] CHK014 - Are the stage calls (seed, reachable, plan) consistent with "the same studio calls" (analysis calls are not studio calls)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK015 - Are SC-001..006 measurable? [Measurability, Spec §SC-001..006]
- [ ] CHK016 - Does each story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1..3]

## Scenario and Edge Case Coverage

- [ ] CHK017 - Are failure paths per entry defined with the condition 5 unit class? [Coverage, Spec §US2, §FR-010]
- [ ] CHK018 - Are E50 edge cases (no binaries, missing command, not seedable, unreachable, dropped, too few codes, repair failure, fallback, contrary) specified? [Edge Case, Spec Edge Cases]
- [ ] CHK019 - Are E04 edge cases (missing command, no occurrence, adapter mismatch, MG-286 absent, too few songs, equal recalls, related negatives) specified? [Edge Case, Spec Edge Cases]
- [ ] CHK020 - Are the oracle-raise record and the unchanged E50 freeze sizing specified? [Edge Case, Spec §FR-010]
- [ ] CHK021 - Is a planted failing-verdict case required for every verdict CTest? [Coverage, Spec §FR-015]

## Non-Functional, Safety and No-Peek

- [ ] CHK022 - Is the mock-provider rule explicit (mock only, 0 USD, never resent, never another provider)? [Safety, Spec §FR-003]
- [ ] CHK023 - Are no-peek rules explicit (no registered runs, no holdout or backup, prune before searches)? [Safety, Spec §FR-013]
- [ ] CHK024 - Are privacy rules explicit (shortened paths in items.json, no home paths, no attribution, no S estimates in reports)? [Privacy, Spec §FR-013, §FR-016, Clarifications]
- [ ] CHK025 - Are time bounds stated per test? [Non-Functional, Spec §FR-015]

## Dependencies and Assumptions

- [ ] CHK026 - Are predecessors (G1, G7a, G7b, G6, G4, M1, MG-942 shared parts, MG-913) and the fallback when missing documented? [Dependency, Spec Assumptions]
- [ ] CHK027 - Is the frozen-text rule stated with freeze --check? [Dependency, Spec §FR-016]
