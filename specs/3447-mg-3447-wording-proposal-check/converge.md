# Converge: MG-3447 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (1, low).

Entry point (repository tool, not the product): `mg_repo_check research-records --part proposals --root DIR [--proposal FILE]`:
tools/repo_check/checks/research_records.cpp:141 (MG_REPO_CHECK registration) -> :23 part table (`runProposals`,
`selfTestProposals`) -> tools/repo_check/checks/research_proposals.cpp. P = research_proposals.cpp.
Gate test: the planted cases run in `backlog.cap_0517.ac01_add_checker_research_ledger` (`research-records --self-test`,
tests/repo_check/batches/mg-2149.cmake:4; labels tier_gate; **Passed**), which runs every part's self-test (research_records.cpp:57),
proposals included (P:241-336). `governance.research_proposals` named in plan.md is not registered (amendments/001.md says why).

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001 | P proposal search at any depth | cap_0517.ac01 (proposals/* cases, P:287) | - | none |
| FR-002 | P form rules | cap_0517.ac01 (proposals/form-*, P:317-329) | messages compared line by line (expectOutput) | none |
| FR-003 | P target file from place | cap_0517.ac01 (form-no-claim, P:328) | yes | none |
| FR-004 | as amended (A-001): run by hand on a research/paper checkout | planted cases only; no gate or CI runs the form check on real review files | - | **low: the run on real files is manual; nothing records it** |
| FR-005 | P word-for-word lookup | cap_0517.ac01 (P:287 text cases) | yes | none |
| FR-006 | P lists all failures, read only | cap_0517.ac01 | yes | none |
| SC-001 | manual run on research/paper | none | - | (FR-004 gap) |
| SC-002 | | cap_0517.ac01 (Passed) | - | none |

T005 is open. Money/privacy/lost work: none.
