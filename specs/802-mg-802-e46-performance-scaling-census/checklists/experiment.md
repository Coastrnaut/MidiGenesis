# Experiment and Recorded-Data Requirements Checklist: E46

**Purpose**: requirements quality of MG-802 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature, out of scope per P2)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does plan.md `Registered analysis` copy E46's primary, secondaries, analysis plan, support predicate, stopping and exclusion rules unchanged? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are all outcome classes defined with dispositions, including why `null` is not used and that `not_run` is a blocker? [Completeness, Spec §FR-005]
- [x] CHK004 Is the outcome rule consistent with the registered analysis plan's "no comparison with a threshold"? [Conflict, Spec §FR-005 vs Plan §Registered analysis]
- [x] CHK005 Is every place where the bench cannot do what the entry names (one process per cell, seven stages, per-cell memory, 160 x 8, metric-set ablation, realism points) stated as a reported mismatch rather than silently dropped? [Consistency, Spec §Assumptions]

## Measures

- [x] CHK006 Is the slope defined precisely enough to compute (regressand, regressor, log base irrelevance, cells used, cells left out)? [Clarity, Spec §FR-003, Edge Cases]
- [x] CHK007 Is "range over the repeat census" defined (two censuses, min and max)? [Clarity, Spec §FR-003]
- [x] CHK008 Is the stage share defined with its denominator, given that the pipeline contains the other stages? [Ambiguity, Spec §FR-004]
- [x] CHK009 Is the repeat ratio defined (direction, per cell and stage, summary)? [Clarity, Spec §FR-004]
- [x] CHK010 Is "void" defined concretely (which stages, which cells, failed vs missing)? [Measurability, Spec §FR-005]

## Run conditions

- [x] CHK011 Are grid, warm-ups, iterations and seed concrete? [Completeness, Spec §FR-002]
- [x] CHK012 Is the no-load-control labelling stated with the host metadata to record? [Completeness, Spec §FR-006, Clarifications]
- [x] CHK013 Is it stated that the registered run never runs inside ctest and how it is started? [Clarity, Spec §FR-007]
- [x] CHK014 Is the per-invocation time limit (or its absence) for long cells stated? [Gap]
- [x] CHK015 Is the build requirement (R6-230, runner refusal, Debug never timed) stated? [Traceability, Clarifications]

## Recorded data

- [x] CHK016 Is it stated whether any recorded LLM data is read (none for E46) and that the mock arm is a pipeline check? [Clarity, Clarifications]

## Evidence, constraints and acceptance

- [x] CHK017 Are evidence file paths named? [Traceability, Spec §FR-010]
- [x] CHK018 Are exit codes bound to the R6-061 table with verdicts in result.outcome, and exclusions pre-declared? [Consistency, Spec §FR-008]
- [x] CHK019 Are offline and privacy constraints (no user or machine name, no home path) stated? [Non-Functional, Spec §FR-009]
- [x] CHK020 Is every acceptance scenario traceable to `research.r6_e46` and the dev runs labelled never of record? [Traceability, Spec §SC-004, Divergence note]
- [x] CHK021 Is the Qt-free core constraint stated? [Constraint, Spec §Assumptions]
