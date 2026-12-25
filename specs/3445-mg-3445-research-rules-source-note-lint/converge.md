# Converge: MG-3445 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (2, low).

Entry point (repository tool): `mg_repo_check research-records --part rules [--rules-dir DIR]`:
tools/repo_check/checks/research_records.cpp:141 (registration) -> :21 part table (`runRules`, `selfTestRules`) ->
tools/repo_check/checks/research_rules.cpp:129 (folder, default docs/lab/paper/rules at :13). R = research_rules.cpp.
Gate test: the planted cases run in backlog.cap_0517.ac01_add_checker_research_ledger (`research-records --self-test`,
tests/repo_check/batches/mg-2149.cmake:4; tier_gate; **Passed**), every part included (research_records.cpp:57).

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001..FR-007 | R line rules | cap_0517.ac01 (rules/* planted cases, R:222; from-small-letters, source-two-ids) | failure lines compared (expectOutput) | none |
| FR-008 | R result line | cap_0517.ac01 ("research rules: OK, 2 rules files, 5 source notes", R:184; 0-file cases R:166-168) | yes | none |
| FR-009 | ledger path from research_records.h:15 | cap_0517.ac01 | - | none |
| A-001 | `governance.research_rules_sources` must fail with no rules file | **not registered**: tests/repo_check/batches/research-records.cmake no longer exists at 8d6b3e0d23; absent from ctest-8d6b-names.tsv | - | **gap: the check on the real rules folder (docs/lab/paper/rules, 1 file today) runs in no gate** |
| SC-001 | real rules files pass | none (same reason) | - | (A-001 gap) |
| SC-002 | | cap_0517.ac01 (Passed) | - | none |

Also: tests/test-audit.tsv:2531 still lists governance.research_rules_sources from the removed batch file (stale row, low).
T002 and T004 boxes are open; T002's code exists (R). Money/privacy/lost work: none.
