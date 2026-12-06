# Build Requirements Quality Checklist: Power and MDE calculator (MG-705)

**Purpose**: Unit tests for the requirements of the power calculator: statistical correctness, reference independence, freeze gate, offline and `python -I` constraints
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met in spec/plan/contracts; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all power computations the package must offer listed by test and design (Wilcoxon, sign, McNemar, Wilson/Newcombe, Spearman, TOST, design effect, n for power, MDE)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the Gelman-Carlin design analysis specified with its three outputs and inputs (true effect, SE, alpha)? [Completeness, Spec §FR-002]
- [x] CHK003 Are the fields the CLI prints for an entry enumerated, including the freeze verdict? [Completeness, Spec §FR-004, data-model.md]
- [x] CHK004 Is the evidence file and its schema named? [Completeness, Spec §SC-004, data-model.md]
- [x] CHK005 Are the defaults for an entry that omits alpha, target power or ICC stated? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 Is the effect metric for simulated power defined (standardised paired shift and probability of a positive difference)? [Clarity, Spec §Clarifications Q2, §FR-001]
- [x] CHK007 Is the MDE defined precisely (smallest effect reaching 0.8 at n, search tolerance)? [Clarity, Spec §FR-001]
- [x] CHK008 Are simulation size and seed fixed, with the Monte Carlo SE reported for every simulated value? [Clarity, Spec §Clarifications Q1]
- [x] CHK009 Is "precision-only" defined as a label plus a target half-width, and is a label without a half-width handled? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK010 Is the cluster design effect formula and its ICC source stated? [Clarity, Spec §Clarifications Q3, §Edge Cases]

## Requirement Consistency

- [x] CHK011 Do the "power.py" of the prompt and the single-file stats.py decision agree across spec, plan and contract? [Consistency, Spec §Assumptions, plan.md §Summary]
- [x] CHK012 Are the replication counts consistent between spec (10,000 final, 2,000 searches) and plan performance goals? [Consistency, Spec §FR-001, plan.md §Technical Context]
- [x] CHK013 Is the freeze exit code (7) consistent with the existing freeze tool's refusal code? [Consistency, Spec §FR-005, contracts/stats-power.md]

## Acceptance Criteria Quality

- [x] CHK014 Are tolerances measurable for exact cases (0.01 or stated) and simulated cases (three combined Monte Carlo SEs)? [Measurability, Spec §SC-001]
- [x] CHK015 Is "defines no statistical test of its own" objectively checkable (one definition per package test; calls present)? [Measurability, Spec §SC-002]
- [x] CHK016 Are the three freeze outcomes (sized freezes, underpowered refused, labelled freezes) stated as countable results? [Measurability, Spec §SC-003]
- [x] CHK017 Are performance limits quantified? [Measurability, Spec §SC-005]

## Reference Independence

- [x] CHK018 Is it required that reference values come from a separate script with independent code paths, never typed in? [Completeness, Spec §FR-006, research.md R5]
- [x] CHK019 Is at least one published worked example required, with its source named? [Traceability, Spec §FR-006, plan.md §Reference]
- [x] CHK020 Is byte-identical regeneration of the reference table required? [Clarity, Spec §FR-006]
- [x] CHK021 Is the simulated reference seeded differently from the package so the comparison is not circular? [Clarity, plan.md §Reference]

## Scenario and Edge Case Coverage

- [x] CHK022 Are ties and zero differences addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK023 Is the case where no n reaches 0.8 within the search bound specified? [Edge Case, Spec §Edge Cases]
- [x] CHK024 Are entries the calculator cannot read specified (not_sized, reason printed, not refused) and the limitation recorded? [Coverage, Spec §Edge Cases, research.md R6]
- [x] CHK025 Is it stated that already-frozen entries are not re-judged? [Coverage, Spec §Edge Cases]
- [x] CHK026 Is an unknown entry id at the CLI given a defined exit? [Exception Flow, contracts/stats-power.md]

## Non-Functional, Dependencies and Assumptions

- [x] CHK027 Are offline, 0 USD and standard-library-only constraints stated? [Non-Functional, Spec §FR-007, §Clarifications Q5]
- [x] CHK028 Is the `python -I` import rule (explicit scripts/experiments/ path insert) specified for every entry point? [Non-Functional, Spec §Clarifications Q4, §FR-007]
- [x] CHK029 Is the explicit seeded generator (no global random state) required? [Non-Functional, Spec §FR-003]
- [x] CHK030 Are the dependency on the existing package tests and freeze tool, and the deferral of result.json wiring, documented as assumptions? [Dependency, Spec §Assumptions, plan.md §Assumptions]

## Notes

- S4.1 review 2026-12-06: CHK005, CHK007, CHK009, CHK017 and CHK024 failed on the first pass; spec Edge Cases, FR-001 and SC-005 were amended, then all items were re-evaluated and ticked.
