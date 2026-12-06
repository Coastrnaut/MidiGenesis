# Experiment and Recorded-Data Requirements Checklist: E01

**Purpose**: requirements quality of MG-772 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature, out of scope per P2)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [ ] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [ ] CHK002 Does plan.md `Registered analysis` copy E01's primary metric, analysis plan, stopping rule, exclusion rules and seeds and pinning unchanged? [Consistency, Plan §Registered analysis]
- [ ] CHK003 Are weight, claim family, moves, methods, fallback and support predicate cited from the entry rather than restated? [Traceability, Plan §Registered analysis]
- [ ] CHK004 Are all outcome classes defined with their dispositions, including why `null` is not used and that `not_run` is a blocker? [Completeness, Spec §FR-004]

## Units, arms and measures

- [ ] CHK005 Are the census units concrete (which engine fixtures, which songs, which seeds)? [Clarity, Spec §FR-002, Assumptions]
- [ ] CHK006 Is the build configuration of every arm stated, including the Qt-free host for core-release? [Completeness, Spec §US1]
- [ ] CHK007 Is "engine" and "first differing event" defined measurably for the mismatch classification? [Clarity, Spec §FR-005]
- [ ] CHK008 Is it stated that the /fp:fast ablation never decides the outcome? [Consistency, Spec §US1-3]
- [ ] CHK009 Are the RT-C20-1 perturbations listed and the "upheld" rule defined? [Measurability, Spec §US2]
- [ ] CHK010 Are metric values described as diagnostics compared for identity only (no quality or listening wording)? [Clarity, Gap]

## Exclusions, evidence and traceability

- [ ] CHK011 Are technical-failure exclusions pre-declared, counted and listed, and is an incomplete census named? [Completeness, Spec §FR-008, Edge Cases]
- [ ] CHK012 Are the evidence files named with their paths (result.md, hash tables, mismatch list)? [Traceability, Spec §FR-006]
- [ ] CHK013 Is every acceptance scenario traceable to the named test `research.r6_e01`? [Traceability, Spec §SC-004]
- [ ] CHK014 Is the registered run on the R6-230 evidence build separated from dev dry runs that are never of record? [Traceability, Spec §Divergence note]
- [ ] CHK015 Are the exit-code semantics bound to the R6-061 table with verdicts only in result.outcome? [Consistency, Gap]

## Recorded data, constraints and privacy

- [ ] CHK016 Is it stated whether recorded LLM data is used, and how the LLM-written R6-004 songs are labelled? [Completeness, Gap]
- [ ] CHK017 Are the offline, 0 USD and no-network constraints stated? [Non-Functional, Spec §FR-009]
- [ ] CHK018 Is the Qt-free core constraint (no product change) stated? [Constraint, Gap]
- [ ] CHK019 Is it stated that evidence holds no credentials and no home-directory paths? [Privacy, Gap]
- [ ] CHK020 Are labels per build configuration and toolchain version required, with no cross-machine wording? [Consistency, Spec §FR-010]
