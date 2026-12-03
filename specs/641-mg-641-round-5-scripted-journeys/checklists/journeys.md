# Journeys Requirements Quality Checklist: Round 5 scripted journeys

**Purpose**: Reviewer audit of the MG-641 requirements (oracles, mock labelling, regression, locks/revisions, network,
durability, human control, privacy, keyboard access, evidence) before implementation
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/round5-journeys.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is
done. Generated items stay unchecked; `/speckit-implement` reads but does not change them. Depth: standard; audience:
reviewer (lead).

## Requirement Completeness

- [ ] CHK001 - Are all eight named stages (brief to plan, lint, compile, metrics, critique, revision, album sequencing, export) mapped to at least one journey? [Completeness, Spec §FR-002, Plan §Design]
- [ ] CHK002 - Does the spec list every public surface a step may use, and forbid direct store access? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the oracle's recorded fields and excluded fields both enumerated? [Completeness, Spec §Clarifications, Data model]
- [ ] CHK004 - Is the regeneration procedure documented with an exact command for every journey host? [Completeness, Spec §FR-007, Quickstart]
- [ ] CHK005 - Are lock and revision invariants (stale token refusal, nothing stored on refusal, main branch unchanged before approval) stated as requirements? [Completeness, Spec §FR-014]

## Requirement Clarity

- [ ] CHK006 - Is "mock labelled" defined by where the flag comes from (the provider, not the script)? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "never counted as real" defined with checkable record fields (`mock`, `counts_as_real`, `evidence_class`)? [Clarity, Spec §FR-004, Data model]
- [ ] CHK008 - Is "deterministic" quantified (fixed seeds and clocks, 4-decimal rounding, no ids/times/paths)? [Clarity, Spec §FR-006]
- [ ] CHK009 - Is the failure output on an oracle difference specified precisely enough to act on? [Clarity, Spec §FR-013, Contract]

## Requirement Consistency

- [ ] CHK010 - Do the journey list in the spec, the plan table and the contract table name the same six journeys and stages? [Consistency, Spec §FR-001, Plan §Design, Contract]
- [ ] CHK011 - Is the person-approval simulation described consistently with the MG-626 human-control rule (no MCP tool approves)? [Consistency, Spec §FR-009, Research D5]
- [ ] CHK012 - Is applying the critic diff by the scripted person consistent with the MG-625 contract that the product never applies diffs? [Consistency, Spec §Assumptions, Research D4]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001..SC-005 each be verified from test output or committed files alone? [Measurability, Spec §Success Criteria]
- [ ] CHK014 - Is the checker's self-test required to cover every defect class it claims to check? [Measurability, Spec §SC-004]

## Scenario Coverage

- [ ] CHK015 - Are exception flows (lint error, invalid replies, provider failure, export before approval, stale tokens) each assigned to a journey? [Coverage, Spec §US1-US4]
- [ ] CHK016 - Is the recovery flow after a refused plan (person's local repair with no further request) specified? [Coverage, Spec §US4]
- [ ] CHK017 - Is the announced offline fallback required to be refused when the announcement was not shown? [Coverage, Contract]

## Edge Case Coverage

- [ ] CHK018 - Is behaviour defined when a mock receives more requests than scripted replies? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is behaviour defined for a missing oracle file and for a later feature's intended hash change? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK020 - Is "no unintended network" stated as a requirement and is its evidence named (no network code linked, mocks only)? [Non-functional, Spec §FR-010, Plan §Negative/security]
- [ ] CHK021 - Are privacy requirements for records (no user-profile paths, no key-shaped text) stated and checked? [Privacy, Spec §FR-008]
- [ ] CHK022 - Is keyboard access explicitly scoped (no UI added; studio keyboard journeys remain MG-568/MG-539)? [Accessibility, Spec §NFR-004]
- [ ] CHK023 - Is durability scoped honestly (in-memory store for in-process journeys; the process journey uses the real SQLite store)? [Durability, Plan §Technical Context]
- [ ] CHK024 - Are run-time limits quantified for both journey hosts? [Performance, Spec §NFR-001, Plan]

## Dependencies & Assumptions

- [ ] CHK025 - Is the MG-640 predecessor divergence and the list of pending features that will change oracles recorded? [Dependency, Spec §Context, Plan §Divergence]
- [ ] CHK026 - Is prior regression coverage required (existing tests and fixture hashes unchanged, only one shared include line)? [Dependency, Spec §NFR-002]
- [ ] CHK027 - Is the evidence required by the feature (red phase, build/test logs, source revision under .autonomy/evidence/MG-641) named? [Evidence, Plan §Constitution V, Gap]

## Notes

- Gaps resolved in the spec during this audit: FR-014 (lock/revision invariants), NFR-004 (keyboard access scope),
  NFR-005 (evidence). All items are left unchecked for the reviewer.
