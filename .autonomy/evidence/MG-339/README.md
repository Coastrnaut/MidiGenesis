# MG-339 Durable proposal receipt: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1 (QSQLITE, SQLite 3.53.0). Light-check policy: Release build + targeted ctest, Qt-free core build +
core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | New tests failing against stubbed attempt records and journal (before implementation) |
| build-release.log | Full Release build (/W4 /WX clean) |
| ctest-release.log | `workspace|governance.|docs.|research` subset: 70/70 passed |
| ctest-crash-repeat10.log | test_workspace_crash repeated 10 times (child killed with TerminateProcess at both points): all passed |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and workspace core tests: 10/10 passed |

Limits: process kill only (TerminateProcess via QProcess::kill); no power-cut, drive-cache or file-system ordering
behaviour is exercised or claimed. No provider was contacted; provenance labels in tests are native/test labels.
User-profile paths in logs are replaced by %USERPROFILE%.
