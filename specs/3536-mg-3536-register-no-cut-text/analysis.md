# Specification Analysis Report: MG-3536

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | LOW | spec.md Assumptions; ledger row | Ledger counts (98 verdicts, 189 titles) differ from the measured counts on current inputs (0, 163) | Kept: the assumption states why; quickstart Result records the measured numbers |
| U1 | Underspecification | LOW | spec.md FR-007 | Recording depends on a gate revision containing research/paper 7593af560, which engineering does not control | Kept: lead decision 2026-12-18; named in the handback |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T002, T003 | source comparison, before and after |
| FR-002 | yes | T004 | header line |
| FR-003 | yes | T004 | two runs, both files |
| FR-004 | yes | T005 | counted outputs |
| FR-005 | yes | T001 | scratch worktree only; no engineering source edit |
| FR-006 | yes | T001-T006 | offline, `python -I`, tree restored |
| FR-007 | n/a | - | recording is the lead's step |
| SC-001..SC-004 | yes | T002-T005 | |

**Constitution alignment**: no issue (no code, no Qt, no new Python in the repository, offline).

**Unmapped tasks**: none (T006 serves FR-006 and the record).

**Metrics**: 7 FRs, 4 SCs, 6 tasks; coverage 100% of buildable requirements; ambiguity 0; duplication 0; critical 0.

**Next actions**: proceed to implement.
