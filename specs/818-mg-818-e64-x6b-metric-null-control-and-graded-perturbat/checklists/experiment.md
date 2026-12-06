# Experiment and Recorded-Data Requirements Checklist: E64

**Purpose**: requirements quality of MG-818 before tasks (reviewer: slot-6 agent)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does the plan's registered analysis match E64's design, primary, secondaries, analysis plan, exclusion rules and support predicate in substance? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are the outcome classes defined, including why `null` is not used? [Clarity, Spec §FR-007]
- [x] CHK004 Is the falsifier (any metric moves under the null control) stated with the consequence (named, invalid until fixed)? [Completeness, Spec §US1-2, FR-007]

## Units and data

- [x] CHK005 Are the units defined concretely (24 songs x (1 null + 3 kinds x 3 strengths) = 240 cells)? [Clarity, Spec §FR-002]
- [x] CHK006 Is "a metric moves" defined, including known/unknown changes? [Measurability, Spec §FR-003, Edge Cases]
- [x] CHK007 Are the null-control forms and the treatment of the plan-text to SMF format loss stated and justified? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK008 Are the three strengths of each perturbation kind quantified and their seeds named? [Clarity, Spec §Clarifications, FR-005]
- [x] CHK009 Is it required that the expected metrics per kind are fixed before the run and recorded? [Completeness, Spec §FR-005, SC-003]
- [x] CHK010 Are "monotone response" and the Spearman variable pair defined? [Measurability, Spec §FR-006]
- [x] CHK011 Is the writer identity check (perturbation artefacts separated from writer artefacts) a requirement with a consequence? [Completeness, Spec §FR-005]

## Recorded data and privacy

- [x] CHK012 Is it stated that no provider is contacted, 0 USD, no LLM data read and the holdout never read? [Security, Spec §FR-009, Clarifications]
- [x] CHK013 Are dev dry runs labelled never of record, with the run of record left open? [Traceability, Spec §Divergence note]
- [x] CHK014 Is keeping every written song as an importable .mid with a sha256 index required? [Completeness, Spec §FR-010]

## Dependencies

- [x] CHK015 Are the studio commands relied on (`analyze --all`, `export --format mgproj|mid`) and their input formats stated as assumptions? [Dependency, Spec §Assumptions]
- [x] CHK016 Is the divergence note present with the pass condition (frozen-build run after MG-769 through MG-786)? [Traceability, Spec §Divergence note]

## Acceptance

- [x] CHK017 Is each success criterion tied to a named test or count? [Measurability, Spec §SC]
- [x] CHK018 Are technical-failure exclusions defined as pre-declared, counted and listed, with no value-based exclusion? [Completeness, Spec §FR-008]
- [x] CHK019 Are evidence file paths named (result.md and perturbations.json under results/E-64/)? [Traceability, Spec §Divergence note, FR-005]
- [x] CHK020 Are edge cases (unknown both sides, drum pitches, inapplicable perturbation, crash) covered? [Coverage, Spec §Edge Cases]
