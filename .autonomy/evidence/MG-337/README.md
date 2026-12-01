# MG-337 Durability policy: evidence

Source base: see source-revision.txt (worktree branch; the feature commit follows it). Host: owner's Windows 11
development machine, MSVC + Qt 6.11.1 (QSQLITE, SQLite 3.53.0). Light-check policy (lead rules 2026-11-30): Release
build + targeted ctest, Qt-free core build + core ctest; Debug not built here (the lead gate builds it).

| Log | What |
|---|---|
| red-phase.log | Both new tests failing against stub implementations (before implementation) |
| configure.log, build-release.log | Release configure and full build (/W4 /WX clean) |
| ctest-release.log | `workspace|governance.|docs.|research` subset, Release: 65/65 passed |
| ctest-writer-repeat40.log | test_workspace_writer and test_workspace_durability repeated 40 times (convergence T022 fix) |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build (Debug preset) and workspace core tests: 8/8 passed |

Observed limits: process-level evidence only (statement-hook fault at COMMIT inside one process; simulated WAL refusal
through a test option; the in-memory target as an unsimulated refusal). No power-cut, drive-cache, network share or
mapped-drive behaviour was tested or is claimed.

Convergence finding T022: writing a durability event on every writable open starved reader opens behind the single
writer in test_workspace_writer (readerSnapshots == 0 in about 1 of 10 runs); fixed by recording only when the modes
change, verified by the 40x repeat. A separate intermittent failure of core.workspace_read_model_standalone (memory
store, not touched by this feature) was seen once in a 30x repeat under concurrent build load and passed 30/30 in
isolation; reported to the lead, not fixed here.

User-profile paths in the configure logs are replaced by %USERPROFILE% / %LOCALAPPDATA%.
