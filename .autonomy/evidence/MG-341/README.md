# MG-341 In-flight uncertainty: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1 (QSQLITE, SQLite 3.53.0). Light-check policy: Release build + ctest, Qt-free core build + core ctest;
Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | New tests failing against MG-341 journal stubs (before implementation) |
| build-release.log | Full Release build (/W4 /WX clean) |
| ctest-release-full.log | Full Release ctest (all tests, -j 16), run once at the end of the MG-337..MG-341 batch: 500/500 passed |
| ctest-release-converge.log | `workspace|governance.|research` subset after the convergence tests (T013, T014): 70/70 passed |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and workspace core tests: 12/12 passed |

Limits: the sender in tests is a local stand-in writing a request log; no provider was contacted and no real
interrupted stream was produced. The choices are a model for the later recovery/composer UI (keyboard and screen-reader
rendering not part of this feature). Process kill only (TerminateProcess). User-profile paths in logs are replaced by
%USERPROFILE%.
