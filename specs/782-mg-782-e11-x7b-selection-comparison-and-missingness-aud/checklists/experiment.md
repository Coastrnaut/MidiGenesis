# Experiment and Recorded-Data Requirements Checklist: E11

**Purpose**: requirements quality of MG-782 before tasks (reviewer: slot-2 agent)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.

## Registration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does the plan's registered analysis match E11's primary, secondaries, analysis plan and exclusion rules word for word in substance? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are the outcome classes defined, including why `null` is not used? [Clarity, Spec §FR-005]
- [x] CHK004 Is the incomplete-census rule (falsifier n/a) stated with a coverage table? [Completeness, Spec §US1-2]

## Units and data

- [x] CHK005 Are the 48 pools defined concretely (songs, blocks, seeds)? [Clarity, Spec §Clarifications, Plan §Design 2]
- [x] CHK006 Is the source of the pass value (R6-007, plan-level) stated? [Clarity, Spec §Assumptions]
- [x] CHK007 Are the secondaries defined as computable quantities (missingness rate, Kendall tau, conflict, top-3 expectation)? [Measurability, Plan §Design 4]

## Recorded data and privacy

- [x] CHK008 Is it stated that no provider is contacted, 0 USD, and no prompt or reply text enters results? [Security, Spec §FR-007]
- [x] CHK009 Are dev dry runs labelled never of record, with the run of record left open? [Traceability, Spec §Divergence note]

## Dependencies

- [x] CHK010 Is the MG-720 `lab rank` dependency and the adapter verification on the frozen build stated? [Dependency, Spec §Assumptions]
- [x] CHK011 Is the divergence note present with the pass condition (frozen-build run after MG-769 through MG-786)? [Traceability]

## Acceptance

- [x] CHK012 Is each success criterion tied to a named test or count? [Measurability, Spec §SC]
- [x] CHK013 Are technical-failure exclusions defined as pre-declared, counted and listed? [Completeness, Spec §FR-006]
- [x] CHK014 Are evidence file paths named (result.md under results/E-11/)? [Traceability, Plan §Technical Context]
