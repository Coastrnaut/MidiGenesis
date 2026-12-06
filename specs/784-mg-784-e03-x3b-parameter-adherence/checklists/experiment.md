# Experiment and Recorded-Data Requirements Checklist: E03

**Purpose**: requirements quality of MG-784 before tasks (reviewer: slot-6 agent)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [ ] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [ ] CHK002 Does the plan's registered analysis match E03's primary, secondaries, analysis plan, fallback and exclusion rules in substance? [Consistency, Plan §Registered analysis]
- [ ] CHK003 Are all outcome classes (support, null, contrary, not_estimable) defined with their conditions? [Clarity, Spec §FR-004]
- [ ] CHK004 Is the falsifier (entry p >= 0.05 or any dead zone) reflected in the outcome rules? [Consistency, Spec §FR-004, Clarifications]
- [ ] CHK005 Is the single raw primary p defined (largest of the five, intersection-union) and is the absence of adjusted values stated? [Clarity, Spec §FR-003, FR-004]

## Units and data

- [ ] CHK006 Are the grid levels, songs, seeds and counts stated concretely for every parameter and the interaction arm? [Completeness, Spec §FR-002, Contract]
- [ ] CHK007 Is each parameter's plan edit and measured counterpart defined, including songs without a carrier? [Clarity, Contract, Spec §Edge Cases]
- [ ] CHK008 Is "dead zone" defined measurably, and is RT-C16-2's threshold stated? [Measurability, Spec §Clarifications]
- [ ] CHK009 Is the handling of an undefined per-song rho and of ties defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Are the estimate, its interval and the MDE (with unit) defined? [Clarity, Spec §FR-003, Plan §Design]

## Recorded data and privacy

- [ ] CHK011 Is it stated that no provider is contacted, 0 USD, no LLM data, no resend or provider switch, and that the holdout is never read? [Security, Spec §FR-009, Clarifications]
- [ ] CHK012 Are dev dry runs labelled never of record, with the run of record left open? [Traceability, Spec §Divergence note]

## Dependencies

- [ ] CHK013 Are the MG-653, MG-673, MG-721 and MG-769 dependencies and the adapter verification on the frozen build stated? [Dependency, Spec §Assumptions, Divergence note]
- [ ] CHK014 Is the divergence note present with the pass condition (frozen-build run after MG-769)? [Traceability]

## Acceptance

- [ ] CHK015 Does every user story have Given/When/Then scenarios and an independent test? [Completeness, Spec §User Stories]
- [ ] CHK016 Is each success criterion tied to a named test or count? [Measurability, Spec §SC]
- [ ] CHK017 Are technical-failure exclusions defined as pre-declared, counted and listed, with no exclusion by metric value? [Completeness, Spec §FR-007]
- [ ] CHK018 Are evidence file paths named (result.md and per-song.json under results/E-03/)? [Traceability, Spec §FR-008]
