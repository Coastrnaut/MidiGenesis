# Experiment Requirements Checklist: E09 seed variance

**Purpose**: requirements quality of MG-780 before tasks (reviewer: slot-7 agent)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does the plan's registered analysis match E09's primary, secondaries, analysis plan, support predicate and exclusion rules in substance? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are the outcome classes defined, including when `not_estimable` applies and why no p is reported? [Clarity, Spec §FR-005]
- [x] CHK004 Is the falsifier (composite ICC < 0.5) stated as `contrary` and reported like support? [Completeness, Spec §US1-2]

## Units and data

- [x] CHK005 Are the 480 units defined concretely (24 named briefs, 20 named seeds, the same for every brief)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 Is "the composite" defined by a named product score and its objectives recorded? [Clarity, Spec §Clarifications]
- [x] CHK007 Is missing-value handling for per-metric ICC defined (null never 0, minimum known counts, undefined ICC reason)? [Edge Case, Spec §Clarifications, US2-2]
- [x] CHK008 Is the interval method of the primary (brief-cluster bootstrap, resamples, seed) stated? [Clarity, Spec §FR-003]
- [x] CHK009 Are the related-by-construction pairs (main-02/main-03, main-13/main-15) named with their source and their treatment (primary unchanged, labelled sensitivity)? [Coverage, Spec §Clarifications, Edge Cases]

## Offline and privacy

- [x] CHK010 Is it stated that no provider is contacted, 0 USD, and no product change is made? [Security, Spec §FR-008]

## Dependencies

- [x] CHK011 Is the MG-721 status and the statistics functions used stated, with why the method gate does not apply to a check? [Dependency, Spec §Divergence note]
- [x] CHK012 Is the divergence note present with the pass condition (frozen-build run after MG-769 through MG-786) and the open run-of-record task? [Traceability, Spec §Divergence note]
- [x] CHK013 Are the studio commands the analysis depends on, and the adapter check on the frozen build, stated as assumptions? [Assumption, Spec §Assumptions]

## Acceptance

- [x] CHK014 Is each success criterion tied to a named test or a count, with the anchored ctest line? [Measurability, Spec §SC]
- [x] CHK015 Are technical-failure exclusions defined as pre-declared, counted and listed, and their effect on the outcome stated? [Completeness, Spec §FR-006, Edge Cases]
- [x] CHK016 Are evidence file paths named (result.md, per-metric.json, manifest under results/E-09/)? [Traceability, Spec §Divergence note, FR-007]
