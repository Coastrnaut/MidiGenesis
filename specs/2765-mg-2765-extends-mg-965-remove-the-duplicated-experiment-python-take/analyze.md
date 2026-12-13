# Specification Analysis Report: MG-2765

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | LOW | tasks.md T004 | test-audit row is conditional ("if the audit requires it") | resolve at implement by running `governance.*` once; keep |
| F1 | Inconsistency | LOW | plan.md Technical Context vs research.md | plan says "JSON walk to the MG-965 record"; research chose a text slice then `string(JSON)` | wording only; research.md is authoritative |

**Coverage**

| Key | Task | Notes |
|-----|------|-------|
| FR-001 | T001 | |
| FR-002 | T002 | |
| FR-003 | T003, T004 | |
| FR-004 | T003 | 5 planted inputs |
| FR-005 | T005 | byte check |
| SC-001..003 | T005 | |

Constitution: no conflict (CMake script, no Python, offline, Qt-free core untouched). Unmapped tasks: none.
Metrics: 5 FR, 3 SC, 5 tasks, coverage 100%, 0 ambiguities, 0 duplicates, 0 critical. Proceed to implement.

## 2026-12-13

Checked again after the code was written.

Checklist: 11 of 11 and 16 of 16 items read again and met. The four facts were compared with commit fa57165b3 and with
amendment 003 of MG-965 once more and are right.

Analysis: 5 of 5 requirements and 3 of 3 success criteria have a task. One path is out of date: plan, tasks and
contract name tests/governance/r8/mg965_wording_note.cmake; the script has since moved to
tests/governance/repo_structure/ and the test is registered with the new path. T002 (the note in the ledger) and T005
(the test run) are open on purpose.

Converge: no new task. The earlier reading said not converged, because the ledger had no note. The lead has recorded
it since (2026-12-12, 17:53 EST) and it holds all four facts in one note, so T002 is ticked. The script was read line
by line against the real form of the ledger and the note; its five planted cases are there. The test was not run.

Converge again, with a named test for each half of every MUST. FR-001 has seven statements and the test looked for
four; the date of the commit, the unchanged calls and the unchanged ids were not looked for. They are now, each with a
planted copy (T006). FR-002 and FR-003: backlog.r8_492.ac01 looks in the ledger record. FR-004: five planted cases.
FR-005 and SC-003 have no test: the files that stayed the same were compared by hand. All phrases were looked up in
the note by hand; the test was not run.
