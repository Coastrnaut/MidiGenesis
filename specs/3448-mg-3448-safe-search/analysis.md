# Specification Analysis Report: MG-3448

Run on 2026-12-12 over spec.md, plan.md and tasks.md. The lead asked for the result as a file and for fixes at once.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| E1 | Coverage | MEDIUM | spec Edge Cases, tasks T004 | Links and unreadable files had no planted case | Fixed: both added to T004; plan design 5 names the replaceable open function |

| Requirement | Tasks |
|---|---|
| FR-001, FR-006, FR-007, FR-008 | T003 (cases T002, T004) |
| FR-002, FR-003, FR-004, FR-005, SC-001 | T002, T003 |
| FR-009, SC-002 | T004 |
| FR-010 | T002, T004 |
| SC-003 | T006 |

Constitution: no conflict. Unmapped tasks: none (T001 and T005 are set-up and registration).
Metrics: 10 FR, 3 SC, 6 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.
Next: implement.

## Second run, after the code review (2026-12-12)

| ID | Category | Severity | Summary | Resolution |
|----|----------|----------|---------|------------|
| E2 | Security | CRITICAL | The walk read ignored files, API key files among them | FR-001, FR-003; T007, T008 |
| E3 | Coverage | HIGH | Copies such as `<sealed name>-copy` outside `out` were read | FR-002; T007, T008 |
| E4 | Ambiguity | MEDIUM | "No match" did not say what was not searched | FR-008; T007, T008 |
| E5 | Coverage | MEDIUM | `--name` with a folder, a foreign root and an unresolvable root | FR-005, FR-011; T007, T008 |
| E6 | Consistency | MEDIUM | MG-1851 describes the same command with exit 1 | FR-009, contract |

The requirement table above is replaced by: FR-001..FR-011, SC-001, SC-002 -> T007, T008; SC-003 -> T006. Coverage 100%.
