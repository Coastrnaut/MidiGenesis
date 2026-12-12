# Specification Analysis Report: MG-1181

Run 2026-12-11 over spec.md, plan.md, tasks.md, data-model.md and contracts/cli.md (read-only pass; remediation of
MEDIUM findings applied afterwards in the same commit, autonomous run).

| ID | Category | Severity | Location(s) | Summary | Remediation |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | MEDIUM | spec Clarifications Q2, FR-001, FR-005; data-model; T002 | A `writers` line added to each wave list would change MG-1125's wave file format, which its `governance.r8_wave_rows` check reads row by row | Applied: writers move to a separate `tests/fixtures/wave_audits/<wave-id>.writers` file; wave formats unchanged |
| U1 | Underspecification | MEDIUM | spec FR-001 | FR-001 had two overlapping parenthetical lists from the clarify integration | Applied: one sentence naming the audit file, the writers file and the three wave kinds |
| C1 | Coverage | LOW | spec FR-009 | "No duplicate count check" has no task; it is a scope rule | None needed |
| A1 | Ambiguity | LOW | spec FR-001 | Where MG-1086 keeps its spec retirement wave lists is fixed by MG-1086 at its unpark | Read at implementation; T011 names it |

**Coverage**: FR-001..FR-010 and SC-001..SC-005 map to tasks except the scope rule FR-009. Tasks without a requirement:
none.

**Constitution**: no conflicts (Qt-free core untouched, C++ tooling, record preservation, tests first, check never reads
`manual/`).

**Metrics**: 15 requirements, 15 tasks, coverage 100% of buildable requirements, 0 ambiguities above LOW, 0
duplications, 0 critical issues.

**Next**: implement only after the start condition in tasks.md holds.
