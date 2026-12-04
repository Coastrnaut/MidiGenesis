# MG-335 Workspace health: research note

Feature: workspace health report and write guard. Spec: specs/335-mg-335-workspace-health/. Decision context:
ADR R3-0001 "Durability and backup" (typed disk-full, permission and corruption errors; sticky save failures).

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S594 Microsoft Learn, GetDiskFreeSpaceExW | The free bytes available to the calling user can be less than the volume's free bytes when per-user quotas apply | The safety margin is compared with the space available to the user (`std::filesystem::space(...).available`); unknown space is reported, not refused | tests/core_standalone/workspace_health_check.cpp checkReport; tests/workspace_qt/test_ws_cli.cpp healthReportAndGuardedWrites |
| S595 SQLite, PRAGMA integrity_check and quick_check | integrity_check finds misordered or malformed entries, missing pages, freelist and constraint problems but not foreign-key violations; quick_check skips unique and index-content checks | The write gate uses the full check (adapter `integrityProblems`: integrity_check, foreign_key_check, blob re-hash) once when a writing command opens the workspace, not before every save | test_ws_cli healthReportAndGuardedWrites (damaged copy) |

Limits: disk-full is simulated (a margin above the free space, and the memory store's injected commit failure); no
real full-drive or power-loss behaviour is claimed. A damaged file whose first page is intact and one that cannot be
opened at all are both reported as damaged (exit 5).
