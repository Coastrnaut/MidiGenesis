# Build Requirements Quality Checklist: MG-869 (reduced) close of Python and PowerShell tooling

**Purpose**: Unit tests for the requirements of this feature (build domain set) before tasks and implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Scenarios]
- [x] CHK002 Is every allowed place named with its reason, and every temporary entry with its successor? [Completeness, Spec §Context, FR-002]
- [x] CHK003 Are all eight scripts deleted by this feature listed, each with its callers and successor? [Completeness, Spec FR-008, Plan §Deletions]
- [x] CHK004 Is the retirement record of governance.run_gates_worktree specified field by field? [Completeness, Spec FR-010]
- [x] CHK005 Are the guarded docs for the docs rule enumerated? [Completeness, Spec §Context, FR-005]
- [x] CHK006 Is the content of scripts/README.md specified (what is left and why)? [Completeness, Spec FR-011]

## Requirement Clarity

- [x] CHK007 Is "Python or PowerShell file" defined by exact extensions and letter-case handling? [Clarity, Spec §Context]
- [x] CHK008 Is folder matching defined to prevent look-alike paths (whole path components)? [Clarity, Spec §Edge Cases, FR-002]
- [x] CHK009 Is "names a deleted script" defined precisely (whole-word file name)? [Clarity, Spec FR-005, §Edge Cases]
- [x] CHK010 Are success criteria measurable (case counts, 0 unexplained files, 0 docs hits, 2/2 tests)? [Measurability, Spec §SC]
- [x] CHK011 Is the time bound of the guard quantified? [Clarity, Spec FR-012]

## Requirement Consistency

- [x] CHK012 Do the Clarifications (scripts/r6 unaffected; offline, 0 USD) agree with FR-002 and FR-012? [Consistency, Spec §Clarifications]
- [x] CHK013 Do the spec Assumptions (premerge_check.py to MG-869b, repo_files private copy) agree with FR-008 and the plan's deletion table? [Consistency, Spec §Assumptions, Plan §Deletions]
- [x] CHK014 Are both recorded divergences (owner pull-forward, lead split) stated consistently in spec and plan? [Consistency, Spec §Context, Plan §Summary]

## Error and Exit-Code Semantics

- [x] CHK015 Are exit codes defined for every outcome (0 OK, 1 defects, 2 input error) with no new code? [Spec FR-001, contracts]
- [x] CHK016 Is the behaviour defined for an unreadable doc, an unreadable file list and a missing ADR (exit 2)? [Edge Case, Spec §Edge Cases, US4-3]
- [x] CHK017 Is the agent_slot failure when no mg_ledger is found defined, including that the slot is unchanged? [Exception Flow, Spec US5-2, FR-009]

## Traceability

- [x] CHK018 Does every acceptance scenario map to a named test and an evidence file? [Traceability, Plan §Traceability]
- [x] CHK019 Are the evidence files named (allowlist.md, parity.md, retired output) with command, exit code, log sha256 and revision? [Traceability, Spec FR-013]
- [x] CHK020 Is the parity record's case set and content defined for the workspace ADR port? [Traceability, Spec FR-007, SC-004]

## Constraints

- [x] CHK021 Are the Qt-free, offline (zero outbound connections, 0 USD), no-process-start constraints stated for the new checks? [Constraint, Spec FR-012]
- [x] CHK022 Is the portable rule (no cmd/powershell/Windows-only CMake) stated for the CMake changes? [Constraint, Spec FR-012]
- [x] CHK023 Is privacy of evidence (no credentials, no user home paths) required? [Constraint, Spec FR-013]
- [x] CHK024 Is the boundary on research-owned docs (docs/lab outside engineering, CLAUDE.md Research lead section) stated? [Constraint, Spec §Assumptions, §Edge Cases]
- [x] CHK025 Is it stated that no ledger entries are created for MG-869b/MG-869c here? [Scope, Spec §Context]

## Notes

- Reviewed in S4.1 before /speckit-tasks.
