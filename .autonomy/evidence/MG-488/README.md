# MG-488 Context minimization - evidence

Worktree agent run on 2026-11-30, on top of MG-487 (commit b6c6594). The feature was moved ahead of MG-485, and the
divergence is recorded in the spec and plan.

- `red-phase-build.log`: `test_context_minimization` failed to compile (C1083: `midigenesis/ai/context_scope.h`
  missing) before the contract existed.
- `build-release.log`, `ctest-release-targeted.log`: Release (/W4 /WX) is clean, 64/64 passed. The run covers the new
  `test_context_minimization` and `test_context_chain` plus every provider, privacy, payload, consent, orchestration,
  MCP, audit, streaming and structured-output suite (the raw-media guard sits in the shared privacy layer). The first
  run showed one wrong expectation: a WAV header contains NUL bytes and was classified "binary". The detector now
  checks file signatures before NUL bytes.
- `build-release-converge.log`, `ctest-release-converge.log`, `converge-test_context_minimization.txt`: convergence
  tasks T012-T014, 65/65 passed. While testing the 400-character constraint cap, a run of about 600 unbroken
  characters made the existing MG-179 `redactText` throw `std::regex_error(error_complexity)`. That broke the "send never
  throws" contract of every chain. `redactText` now catches the error, replaces runs longer than 256 characters with
  `[long token]` and runs the patterns again. If they still fail, it withholds the whole text. Unredacted text never
  passes. The regression test `redactionSurvivesLongRuns` covers 100 to 50 000 characters.
- `ctest-release-governance.log`: `ux|design|governance|docs|research`, 55/56 passed. The one failure is the
  pre-existing `governance.research_register` from main (see MG-486 evidence).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 219/219 passed (rebuilt after the redaction fix), including the
  `core.provider_routing` smoke of the scoped context and the raw-media detector.
- `arch-check.log`, `research-check.log`: the architecture is clean; source S438 was added and S437 extended.

The fixtures are synthetic (generated notes, invented markers). No real provider was contacted.
