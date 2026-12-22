# Specification Analysis Report: MG-2462

Run: speckit-analyze, 2026-12-22 (read-only pass; remediation in the next commit).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec US1 Independent Test, T005 | "the stored records of both remain" (FR-003) is not asserted in T005 | Add: both candidates and both proposals still load by id after folding |
| U1 | Underspecification | LOW | plan Summary, T004 | `availableProposals` has no caller in src/ outside request_journal.cpp today (grep), so the change affects only tests and future surfaces; not stated | Note it in research R1 so the implementer does not search for GUI callers |
| I1 | Inconsistency | LOW | spec FR-003 vs contract | Spec says folded deliveries are not offered "from the candidate list"; `proposal(id)` can still approve one by id | Keep (audit path), state in the contract that approving a folded proposal by id is still a person's explicit choice |
| A1 | Ambiguity | LOW | T008 | "the MG-356 kill helper" is not named | Name it: the QProcess kill in tests/workspace_qt/test_workspace_persistence_e2e.cpp |

**Coverage**: FR-001..FR-008 and SC-001..SC-004 all map to tasks (FR-001..004: T002-T005; FR-005: T006-T008; FR-006: T009-T010; FR-007: T005, T008, T010; FR-008: T008, T011). 100%.

**Constitution**: no issues. **Unmapped tasks**: none.

**Metrics**: 8 FR, 4 SC, 11 tasks, coverage 100%, CRITICAL 0, HIGH 0, MEDIUM 1, LOW 3.

## Remediation (applied)

- C1: T005 asserts both records load after folding. U1: research R1 notes no current caller. I1: contract states the
  by-id audit path. A1: T008 names the kill helper.
