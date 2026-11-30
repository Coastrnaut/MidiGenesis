# Benchmark Requirements Quality Checklist: MG-286 Comparative benchmark

**Purpose**: Reviewer-owned audit of requirement quality for the comparative benchmark (held-out procedure, paired
scores, costs, time, real-model blockers, offline/provenance constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Is each of the six requested system variants (procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools, critique/evolution) mapped to an arm or a blocked entry? [Completeness, Spec §Assumptions, §FR-005]
- [ ] CHK002 - Are the per-cell fields (outcomes, hash, evaluations, time, tokens, cost, network calls) enumerated? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the owner procedure for the held-out final evaluation specified, including the hash commitment it must match? [Completeness, Spec §US3, §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "matched budgets" defined as an exact quantity shared by the critique arms? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK005 - Is the arm-to-engine mapping specific enough to reproduce each arm? [Clarity, Clarifications]
- [ ] CHK006 - Is the role of prompt hints versus prompt text unambiguous? [Clarity, Spec §FR-012]

## Requirement Consistency

- [ ] CHK007 - Are arm definitions consistent with the frozen preregistration v1 descriptions? [Consistency, Spec §FR-001]
- [ ] CHK008 - Is the statistical plan identical to MG-285 and the preregistration (family, resamples, seed)? [Consistency, Spec §FR-004]
- [ ] CHK009 - Is the tuning-set labelling (exploratory) consistent with the protocol's confirmatory holdout analysis? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK010 - Are coverage (360 cells), determinism and blocked-arm counts measurable? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 - Is the timing requirement separated from deterministic acceptance? [Measurability, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are generation failures, unknown metrics and all-zero differences addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are refusal paths for wrong hash and holdout in development mode specified with error codes? [Coverage, Spec §SC-005]
- [ ] CHK014 - Is the overlap between critique fitness and outcome metrics required to be disclosed? [Coverage, Spec §FR-011]

## Non-Functional, Offline and Provenance

- [ ] CHK015 - Does the spec forbid any provider call and the use of mock results as model results? [Offline, Spec §FR-005]
- [ ] CHK016 - Does the spec forbid comparisons with other products and quality claims? [Honesty, Spec §Run context, §FR-007]
- [ ] CHK017 - Is the guarantee that tests never read the holdout file stated? [Provenance, Spec §FR-010]

## Evidence and Regression

- [ ] CHK018 - Is a reproducibility check of the committed report required? [Regression, Spec §FR-009]
- [ ] CHK019 - Are historical gates (round-1 baseline, protocol checker) named as regressions to keep green? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Items are for the lead reviewer.
