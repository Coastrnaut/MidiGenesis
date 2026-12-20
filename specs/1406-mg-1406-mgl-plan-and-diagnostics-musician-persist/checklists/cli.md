# CLI Contract Checklist: Best-of-N plan attempts (MG-1406)

**Purpose**: Check the quality of the requirements for `studio song create --attempts N` before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality to be met; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are the allowed values of `--attempts`, the error code and the "nothing saved" guarantee all specified? [Completeness, Spec §FR-001]
- [x] CHK002 Are the seeds of the attempts defined exactly (start, count, order)? [Completeness, Spec §FR-002]
- [x] CHK003 Is every failure reason named (compile refused, no notes, no scorable metric, profile unavailable)? [Completeness, Spec §FR-004, data-model]
- [x] CHK004 Is the behaviour when every attempt fails specified (error code, nothing saved, list reported)? [Completeness, Spec §FR-006]
- [x] CHK005 Is persistence and re-reporting on resume and status specified? [Completeness, Spec §FR-007, §US2]

## Requirement Clarity

- [x] CHK006 Is "best" defined by a named score, a named profile rule and an exact tie rule? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 Is the role of coverage in the choice stated? [Clarity, Clarifications]
- [x] CHK008 Is "attempt" defined so that it cannot be read as several provider requests? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 Is the profile rule consistent with the rule that ungated range profiles are never optimisation targets? [Consistency, Spec §Edge Cases]
- [x] CHK010 Are output files (`--out`, `--plan-out`, `--out-dir`) consistent with the kept attempt? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001..SC-003 be measured from the result and the draft alone? [Measurability, Spec §SC-001..003]
- [x] CHK012 Does the acceptance include the ledger's failure modes (last attempt kept, failed attempts dropped)? [Coverage, Spec §US1]
