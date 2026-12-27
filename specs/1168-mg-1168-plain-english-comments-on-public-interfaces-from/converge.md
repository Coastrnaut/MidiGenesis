# Converge: MG-1168 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (not implemented).

At 8d6b3e0d23 there is no `mg_repo_check header-comments` check: no file in tools/, tests/ or cmake/ mentions
`header-comments` or `header_comments`, and `governance.header_comments` is not registered (absent from
ctest-8d6b-names.tsv). No baseline file, no planted fixtures, no command-description field shared by `--help` and a check.
All 15 tasks are open.

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001..FR-012 | none (check missing) | none | **missing** |
| SC-001..SC-004 | none | none | **missing** |

Money/privacy/lost work: none (comments and a read-only check only).
