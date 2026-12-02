# MG-587 One-step Claude connect: evidence

Worktree agent run, 2026-12-01. Base revision: `04ae2f5c` (main). All provider exchanges are scripted MOCK transports or a
127.0.0.1 mock server; no real Claude request was made and no real key was used (every key-shaped fixture contains
"fake"). The real connect check is MG-606 (owner cap).

| Log | What |
|---|---|
| configure-core.log, build-red-core.log | core-only Release configure and build of `claude_connect_check` with the stub implementation |
| red-core.log | red phase: `core.claude_connect` fails (0xc0000409 from a failed Result) against the stub |
| build-core.log, green-core.log | core-only Release build and pass with the implementation |
| configure.log, build-targets.log, build-release.log | full Release configure and build |
| build-targets.log | Release build of the three MG-587 test targets |
| green-targets.log | first targeted run (dialog accessibility assertion failed: label naming policy MG-529; test corrected) |
| green-release.log | targeted Release suite, 29 tests (MG-587 tests, provider regressions, architecture, research, docs, hygiene): 28 passed, `governance.research_register` failed on a fixture id collision in the new Round 4 unit test |
| green-release-rerun.log | `governance.research_register` after the fixture fix: passed |
| build-converge.log, green-converge.log | convergence tasks T020/T021: 3/3 passed |
| test_claude_connect-verbose.log, test_connect_claude_dialog-verbose.log | per-slot QtTest output: 11/11 and 9/9 |
| arch-check.log, research-check.log | architecture and research register checks |

Test-first note: the red phase was recorded for the Qt-free decision logic (`core.claude_connect`, against a stub).
The service-layer and dialog tests (`test_claude_connect`, `test_connect_claude_dialog`) were written alongside their
implementation in the same step, so no separate red log exists for them.

Limitations: the model list fields are as documented on 2026-12-01 (S1030); no real response was observed. The
Windows Credential Manager path is exercised by the existing MG-169 tests; the MG-587 tests use an in-memory store.

User-profile paths printed by CMake in the configure logs were replaced with `%USERPROFILE%` (repo hygiene rule).
