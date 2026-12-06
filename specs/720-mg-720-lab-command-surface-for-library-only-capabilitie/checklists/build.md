# Build Requirements Quality Checklist: Lab command surface (MG-720)

**Purpose**: Merge-gate review of requirement quality (completeness, clarity, consistency, error and exit-code
semantics, traceability, constraints) for the autonomous feature agent and the lead at merge.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/lab-commands.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are the inputs of every lab command named (options and the files they read), including the hint inputs P-hint needs? [Completeness, Spec §FR-002, §FR-005..FR-008]
- [x] CHK002 Does the spec say where `--replay` gets the prompt text of each recorded cell? [Gap, Spec §FR-004]
- [x] CHK003 Is the motif source of `lab detect` (what the detector searches for) specified? [Gap, Spec §FR-006]
- [x] CHK004 Are the objectives `lab rank` ranks on, and which files of the pool directory count as candidates, specified? [Gap, Spec §FR-007]
- [x] CHK005 Are the result fields of `critic-ablation`, `critique-loop`, `qd` and `retry` named, and the critique-loop ablation settings (incl. the MG-281 A1 refinement) listed? [Completeness, Spec §FR-008]
- [x] CHK006 Are the evidence logs of the feature named (location, what each contains)? [Gap]

## Requirement Clarity

- [x] CHK007 Is "engine version" in the arm manifest defined as a concrete value? [Clarity, Spec §FR-002]
- [x] CHK008 Is "byte-identical JSON" scoped (the whole stdout or the result object) and free of run-dependent fields (time, ids, absolute paths)? [Clarity, Spec §FR-009]
- [x] CHK009 Is the match `score` printed by `lab detect` defined, and is "threshold" defined for detectors with fixed options? [Clarity, Spec §FR-006]
- [x] CHK010 Is "the matching `midigenesis generate` call" for P-text and P-hint stated option by option? [Clarity, Spec §FR-003]
- [x] CHK011 Is the prompt grammar used for the A0-A3 constraint set versus P-text/P-hint stated? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK012 Are option names consistent between spec, plan and contract (`--song`, `--out`, `--labels-out`, `--pool`)? [Consistency]
- [x] CHK013 Do the exit codes of the edge cases (parse failure 5, bad level 2, missing file 3, empty pool 5) agree with FR-001 and the contract table? [Consistency, Spec §Edge Cases, §FR-001]
- [x] CHK014 Is the location of the `defaulted` fields (manifest versus result) the same in the edge cases and the data model? [Consistency, Spec §Edge Cases]

## Error and Exit-Code Semantics

- [x] CHK015 Is the outcome and exit code of a missing `--replay` report stated (not_available, exit 0) and distinguished from an unreadable prompt set? [Clarity, Spec §FR-004]
- [x] CHK016 Are exit codes stated for an unknown QD method and an unknown critique-loop mode, and for an invalid retry script? [Gap, Spec §FR-008]
- [x] CHK017 Is the handling of a sealed (holdout) prompt set given to `--replay` stated? [Gap, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK018 Can SC-004 ("0 outbound connections") be verified objectively from the test outputs? [Measurability, Spec §SC-004]
- [x] CHK019 Does SC-003 define "found at its labelled track and bar" precisely enough to judge (which occurrence, which voice)? [Measurability, Spec §SC-003]
- [x] CHK020 Do the named tests cover every FR (each command, replay match/drift/not_available, generate equality)? [Traceability, Spec §SC-001..SC-003]

## Constraints and Dependencies

- [x] CHK021 Are the offline / no-provider / 0 USD and no-resend rules stated for the retry runner, including that only the scripted mock can be used? [Completeness, Spec §FR-011]
- [x] CHK022 Is the experimental status (help text, no user guide, no alias) stated together with the catalog/audit/coverage registration it still needs? [Consistency, Spec §FR-010, §FR-012]
- [x] CHK023 Are the dependencies on R6-010, R6-016, R6-018, R6-019 and MG-286/MG-281 named with the assumption that their behaviour is unchanged by this feature? [Dependency, Spec §Assumptions]
- [x] CHK024 Is the Qt-free placement of the shared logic stated as a constraint (core stays network- and Qt-free)? [Constraint, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
