# Record Safety Checklist: A development resume never changes a registered run's folder

**Purpose**: Are the requirements for telling the kind of a run folder, and for changing nothing on a refusal, complete, clear and consistent?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

## Completeness

- [x] CHK001 Is it stated where a run's kind is written, and from which moment on? [Completeness, Spec §FR-005]
- [x] CHK002 Are all places named that tell the kind of an older folder? [Completeness, Spec §FR-006, data-model]
- [x] CHK003 Is every change that a resume makes today covered by "create, change or remove any file"? [Completeness, Spec §FR-004, research R1]

## Clarity

- [ ] CHK004 Is "unknown kind" defined so that two readers would class the same folder alike? [Clarity, Spec §FR-003]
- [x] CHK005 Is it clear which mark wins when marks differ? [Clarity, Spec §Edge Cases, §FR-006]
- [x] CHK006 Is it stated what the message must tell the operator? [Clarity, Spec §FR-002]

## Consistency

- [x] CHK007 Do the rule for a damaged result in a development run and the rule for an unknown kind agree? [Consistency, Spec §Edge Cases, §FR-003]
- [x] CHK008 Does the rule for a missing mark agree with MG-5356's? [Consistency, Spec §Clarifications]
- [x] CHK009 Is what stays unchanged for the run's own kind consistent with MG-4536 and MG-971? [Consistency, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK010 Are stopped, finished, older and mixed folders each covered by a requirement? [Coverage, Spec §User Story 1, §Edge Cases]
- [x] CHK011 Are a damaged journal, a missing journal and an empty entry folder addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is a run that stops before its first journal record addressed? [Edge Case, Spec §User Story 2]

## Acceptance Criteria and Scope

- [x] CHK013 Can each success criterion be measured by comparing files and exit codes? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 Is the opposite mix (registered programs on a development folder) clearly left out, with its reason? [Scope, Spec §Assumptions]

## Notes

- Ticked only from a reader's written report, named with its sha256 (TICK-RULE).
