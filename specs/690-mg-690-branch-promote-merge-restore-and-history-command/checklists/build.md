# Build Requirements Quality Checklist: Branch, promote, merge, restore and history commands

**Purpose**: Unit tests for the requirements of MG-690 (R6-068), build domain set, merge-gate depth
**Created**: 2026-12-05
**Audience**: autonomous feature agent and the lead at merge
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/studio-branch.md](../contracts/studio-branch.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 - Does every one of the ten commands named in FR-001 have at least one Given/When/Then acceptance scenario? [Completeness, Spec §FR-001]
- [x] CHK002 - Are negative scenarios written as Given/When/Then for each failure named in the feature's failure line (promotion without the flag, conflicted merge, restore overwriting history)? [Completeness, Spec §US1, §US2]
- [x] CHK003 - Are the required and optional options of every command, with their defaults, specified? [Completeness, Contract]
- [x] CHK004 - Is the content of the conflict report (fields per conflict) specified for the refused merge? [Completeness, Spec §FR-005]
- [x] CHK005 - Are the facts compared for "same revisions" (content hash, score hash, operation, parent count, second parent, decision) enumerated? [Completeness, Spec §US1, §SC-001]
- [x] CHK006 - Are the result fields of restore, switch and history commands specified? [Completeness, Contract]

## Requirement Clarity

- [x] CHK007 - Is "explicit promotion" defined by the exact option pair and the refusal when either is missing? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "base revision" defined (revision id of the target head) and when it is required vs optional? [Clarity, Spec §FR-004, Plan Assumptions]
- [x] CHK009 - Is "unchanged" measurable for both hosts (byte-identical files on the persistent host, unchanged heads in memory)? [Clarity, Spec §SC-003]
- [x] CHK010 - Is "switch" on the command line defined without relying on studio window state? [Clarity, Spec §US3, Assumptions]
- [x] CHK011 - Is "REF" (what a source or target may name) defined once and used consistently? [Clarity, Contract]

## Requirement Consistency

- [x] CHK012 - Do the dry-run requirements (FR-010) agree with Clarification Q2 (same exit code as the real run, also for conflicts)? [Consistency, Spec §FR-010, §US1 sc. 4]
- [x] CHK013 - Do the merge/promote requirements agree with Clarification Q4 (R6-025 owns the service-level action; one shared implementation)? [Consistency, Spec §FR-006, Plan Design]
- [x] CHK014 - Are the diagnostic codes and exit codes in spec scenarios identical to the contract table? [Consistency, Spec §US1-4, Contract]
- [x] CHK015 - Do plan Assumptions (base revision required for merge/promote, candidate resolution, defaults) agree with spec FR-002..FR-004? [Consistency, Plan Assumptions]

## Error and Exit-Code Semantics

- [x] CHK016 - Do all exit codes come from the R6-061 table, with no new code introduced? [Exit codes, Spec §FR-001, Plan Design]
- [x] CHK017 - Is it stated that refused writes (conflicts, stale base) are errors with exit 7 rather than verdicts, and that no command of this feature reports a verdict in result.outcome? [Exit codes, Research R2]
- [x] CHK018 - Are the exit codes of existing workspace diagnostics that previously fell through to I/O specified (unknown target -> 2, nothing to restore -> 7)? [Exit codes, Plan Design, Contract]
- [x] CHK019 - Is "refusals write nothing" stated for every writing command? [Exit codes, Spec §FR-002..FR-007, Contract]

## Traceability

- [x] CHK020 - Does every acceptance scenario map to one of the named tests `core.r6_studio_branch` or `cli.r6_studio_branch`? [Traceability, Spec §SC-004]
- [x] CHK021 - Is the evidence file (cli.r6_studio_branch transcript under `.autonomy/evidence/MG-690/`) named? [Traceability, Plan, Quickstart]
- [x] CHK022 - Are the paper reasons (C09-R2, C09-R3, C07-R2) and basis citation traceable to requirements without claiming to move a reason? [Traceability, Spec Input]

## Constraints

- [x] CHK023 - Is the Qt-free requirement for the command logic and the shared action stated? [Constraint, Plan Technical Context]
- [x] CHK024 - Is offline-only (no provider, no network, 0 USD) stated as a requirement? [Constraint, Spec §FR-012]
- [x] CHK025 - Is it required that outputs and evidence contain no credentials, prompts or transcripts? [Constraint, Spec §FR-012]
- [x] CHK026 - Is the person-authored nature of promotion, merge and restore (never autonomous) specified? [Constraint, Spec §FR-002, Plan Constitution]

## Edge Cases

- [x] CHK027 - Are edge cases already-merged source, unknown source, no common ancestor, locked region, wrong hash, non-assistant candidate and workspace in use each assigned a code and exit? [Edge Case, Spec Edge Cases]
- [x] CHK028 - Is behaviour on hosts without a persistent store specified? [Edge Case, Spec Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
