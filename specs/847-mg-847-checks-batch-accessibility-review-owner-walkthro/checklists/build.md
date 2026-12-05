# Build Requirements Quality Checklist: MG-847 checks batch

**Purpose**: Merge-gate review of the requirements quality of MG-847 (R6-271)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Does every behaviour (pass on the current tree, planted defects, parity, deletion) have Given/When/Then scenarios? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Are the negative cases of every ported check enumerated with their count (16, 15, 11)? [Completeness, Spec §US2]
- [x] CHK003 - Are the requirements for the screenshot tool's process-starting modes (dry-run plan, native capture) stated? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the fate of Python checks outside the batch that load code from a deleted script specified? [Completeness, Spec §FR-008, §US3-4]
- [x] CHK005 - Is the absence of separate Python harnesses for these scripts stated, so "no harness stays" is checkable? [Completeness, Spec §Context]

## Requirement Clarity

- [x] CHK006 - Are success criteria measurable (test counts, 100% equal verdicts, 0 name differences, 0 files left)? [Clarity, Spec §SC-001..004]
- [x] CHK007 - Is "verdict" defined (exit code plus defect lines, count and digest)? [Clarity, Spec §Key Entities, §US3-1]
- [x] CHK008 - Are the exact OK and self-test summary lines named for each test? [Clarity, Spec §US1, §US2]
- [x] CHK009 - Is "planted case" defined without implementation terms? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK010 - Do the Clarifications (no window, offline) agree with FR-004, FR-009, SC-004 and the edge cases? [Consistency]
- [x] CHK011 - Do spec assumptions (private pattern copy, registry snapshot dropped) agree with plan Assumptions? [Consistency, Plan §Assumptions]
- [x] CHK012 - Is the list of seven CTest names identical in spec FR-005, the plan and the traceability table (with ux.screenshot_inventory_plan as an extra preserved name)? [Consistency]

## Error and Exit-Code Semantics

- [x] CHK013 - Are the exit codes 0/1/2 defined for every subcommand and kept equal to the old scripts, with no new code introduced? [Clarity, Spec §FR-002, contracts/cli.md]
- [x] CHK014 - Are unreadable-input and tool-timeout behaviours specified? [Coverage, Spec §Edge Cases]

## Traceability

- [x] CHK015 - Does every acceptance scenario map to a named test and an evidence file under .autonomy/evidence/MG-847/? [Traceability, Spec §Traceability]
- [x] CHK016 - Are the evidence logs named (parity.md, ctest-names-before/after.txt, ctest-names.diff, full-release-ctest.log)? [Traceability]

## Constraints

- [x] CHK017 - Are the Qt-free, offline, zero-cost and no-download constraints stated for the new code? [Constraints, Spec §FR-009]
- [x] CHK018 - Is the no-window rule for every studio run stated as a requirement with a measurable criterion? [Constraints, Spec §SC-004]
- [x] CHK019 - Are privacy constraints stated (privacy defects still detected; no user home paths or credentials in evidence)? [Constraints, Gap]
- [x] CHK020 - Is the boundary "no src/ change; scripts, tests, tooling and docs only" stated? [Constraints, Plan §Summary]

## Notes

- Items are reviewed in step 4.1 against spec.md, plan.md and contracts.
