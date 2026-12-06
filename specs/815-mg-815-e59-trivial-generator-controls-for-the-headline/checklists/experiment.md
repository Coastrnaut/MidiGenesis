# Experiment and Recorded-Data Requirements Checklist: E59

**Purpose**: requirements quality of MG-815 before tasks (reviewer: slot-6 agent)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does the plan's registered analysis match E59's primary, secondaries, analysis plan, fallback and exclusion rules in substance? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are all four outcome classes defined with an unambiguous precedence (not_estimable, contrary, support, null)? [Clarity, Spec §FR-005]
- [x] CHK004 Is the primary's single raw p (intersection-union maximum) and the absence of any adjusted value stated? [Completeness, Spec §FR-004, FR-010]
- [x] CHK005 Is the MDE of the primary stated with its source? [Completeness, Gap]

## Units and data

- [x] CHK006 Are the arms and counts defined concretely (24 songs, 3 x 72 controls, seeds, recorded plans per provider)? [Clarity, Spec §FR-002]
- [x] CHK007 Are the trivial generators' shapes (length, tempo, metre, key, pitches, rhythm) specified so they can be reproduced? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the one-import-path requirement stated for every arm, references included? [Consistency, Spec §FR-003]
- [x] CHK009 Is each metric's claimed direction sourced from the R6-006 cards with a rule for metrics that claim none? [Clarity, Spec §FR-007]
- [x] CHK010 Are "ranks a generator above the reference median" and "registry-wide share" defined measurably? [Measurability, Spec §FR-006]
- [x] CHK011 Is the handling of unknown metric values (never 0, counted) stated? [Edge Case, Spec §Edge Cases]

## Recorded data and privacy

- [x] CHK012 Is it stated that no provider is contacted, 0 USD, recorded plans only through the R6-220 loader with hash checks? [Security, Spec §FR-009]
- [x] CHK013 Is it stated that Claude and Qwen sets are never pooled or contrasted, and that absent sources leave them not_estimable without synthesis? [Consistency, Spec §US2]
- [x] CHK014 Is it stated that no prompt or reply text enters any output? [Security, Gap]
- [x] CHK015 Are dev dry runs labelled never of record, the holdout never read and the run of record left open? [Traceability, Spec §Divergence note]

## Dependencies

- [x] CHK016 Is the composite's availability on the studio CLI stated as an assumption with its consequence (not_estimable) and the needed follow-up? [Dependency, Spec §Assumptions, Notes 2]
- [x] CHK017 Are all mismatches between the ledger scope and the preregistration listed? [Traceability, Spec §Notes]

## Acceptance

- [x] CHK018 Is each success criterion tied to a named test or count? [Measurability, Spec §SC]
- [x] CHK019 Are technical-failure exclusions defined as pre-declared, counted and listed? [Completeness, Spec §Edge Cases]
- [x] CHK020 Are evidence file paths named (result.md and per-metric.json under results/E-59/)? [Traceability, Spec §Divergence note, FR-008]
