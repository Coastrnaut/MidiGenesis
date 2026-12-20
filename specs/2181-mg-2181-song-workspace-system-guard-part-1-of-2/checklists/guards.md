# Guards Checklist: Song workspace guards (MG-2181)

**Purpose**: Unit tests for the requirements of MG-2181 (atomicity, origin classification, restore and draft isolation,
cross-role clash report, flush before acknowledgement, test naming)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the "outside effects" that must stay unchanged after an injected failure listed explicitly? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Are all four checkpoint origin classes defined with the condition that selects each? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is it stated where the origin session of a checkpoint is recorded and who records it? [Completeness, Spec §FR-002]
- [ ] CHK004 - Is "written by a job" defined for the cross-role clash rule? [Completeness, Clarifications]
- [ ] CHK005 - Are both a simulated power loss and a failed flush given their own scenario? [Completeness, Spec §US5]

## Requirement Clarity

- [ ] CHK006 - Is "clash" defined by interval (minor second, major seventh) rather than left to judgement? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is "exactly revision N" defined as equality of score hash? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "acknowledged" defined (the store reported success after a full flush)? [Clarity, Spec §FR-006]
- [ ] CHK009 - Is the level of the power-loss simulation stated (process level, no hardware claim)? [Clarity, Spec §FR-007, Assumptions]

## Requirement Consistency

- [ ] CHK010 - Is the cross-role clash list consistently described as report-only (never blocking, not in the digest)? [Consistency, Spec §FR-005, Clarifications]
- [ ] CHK011 - Are the "no automatic restore" statements consistent between the story, FR-003 and the clarifications? [Consistency]
- [ ] CHK012 - Do the save-status rules (failed, never saved) agree between AC-1 and AC-5 scenarios? [Consistency, Spec §FR-001, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK013 - Does each AC map to one named CTest from the ledger? [Traceability, Spec §SC-001..SC-005]
- [ ] CHK014 - Are success criteria expressed as counts that can be checked (0 added records, 100% hash equality)? [Measurability, Spec §SC]
- [ ] CHK015 - Is a negative case (no clash, base clash) included for the clash report? [Measurability, Spec §US4]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Is a failure on a non-main branch addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK017 - Is a checkpoint without any session (plain editing) addressed? [Edge Case, Spec §US2]
- [ ] CHK018 - Are percussion tracks excluded from the clash rule? [Edge Case, Spec Edge Cases]
- [ ] CHK019 - Is a restore of content equal to the head addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK020 - Is the refusal of connection settings that trust the write cache stated? [Coverage, Spec §US5 scenario 3, §FR-006]

## Dependencies, Assumptions and Scope

- [ ] CHK021 - Is it stated that no schema or file format changes are needed? [Assumption, Plan]
- [ ] CHK022 - Are the merged backlog ids that are not carried here named, with the reason? [Scope, Assumptions]
- [ ] CHK023 - Is the Qt-free constraint on the new core pieces stated? [Constraint, Plan]
- [ ] CHK024 - Is it stated that the studio wording is not changed in this feature? [Scope, Assumptions]

## Notes

- `/speckit-implement` reads this state but does not change markers.
