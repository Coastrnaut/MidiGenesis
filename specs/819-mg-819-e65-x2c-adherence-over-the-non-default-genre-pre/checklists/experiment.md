# Experiment and Recorded-Data Requirements Checklist: E65

**Purpose**: requirements quality of MG-819 before tasks (reviewer: slot-2 agent)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does the plan's registered analysis match E65's primary, secondaries, analysis plan and exclusion rules word for word in substance? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are the outcome classes defined, including why `null` is not used? [Clarity, Spec §FR-004]
- [x] CHK004 Is the falsifier (any silent fallback) and the not-observed rule stated with a coverage table? [Completeness, Spec §US1-2, US1-4]

## Units and data

- [x] CHK005 Are the cells defined concretely (presets from the build, 24 briefs, one seed)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 Is the source of the pass value (R6-007 on the realised plan and song) stated? [Clarity, Spec §Assumptions]
- [x] CHK007 Is a silent fallback defined precisely (used != requested, not announced)? [Measurability, Spec §Clarifications]

## Recorded data and privacy

- [x] CHK008 Is it stated that no provider is contacted, 0 USD, and no prompt or reply text enters results? [Security, Spec §FR-007]
- [x] CHK009 Are dev dry runs labelled never of record, with the run of record left open? [Traceability, Spec §Divergence note]

## Dependencies

- [x] CHK010 Is the MG-696 `song create` dependency and the adapter verification on the frozen build stated? [Dependency, Spec §Assumptions]
- [x] CHK011 Is the divergence note present with the pass condition (frozen-build run after MG-769 through MG-786)? [Traceability]

## Acceptance

- [x] CHK012 Is each success criterion tied to a named test or count? [Measurability, Spec §SC]
- [x] CHK013 Are technical-failure exclusions defined as pre-declared, counted and listed? [Completeness, Spec §FR-006]
- [x] CHK014 Are evidence file paths named (result.md and per-preset.json under results/E-65/)? [Traceability, Spec §FR-006]
