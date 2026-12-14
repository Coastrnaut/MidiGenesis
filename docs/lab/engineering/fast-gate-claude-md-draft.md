# CLAUDE.md wording draft: the fast gate (owner decision 96)

A draft only. CLAUDE.md is not edited until the owner confirms this wording in the lead session. Plan and reasons:
docs/lab/engineering/fast-gate-plan.md. Each change below quotes the exact old text, then the new text.

## 1. Hard rules, the "Gates skip Debug" bullet: its first sentences

Old:

> - **Gates skip Debug**: always use `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -P cmake/gate.cmake` (or
>   `cmake --workflow --preset gate`), whose default steps are configure, build-release, test-release, core-configure,
>   core-build-release, core-test-release (owner 2026-12-04: the local gate no longer builds Debug; CI keeps the Debug compile check for the full and the core
>   build. Owner 2026-12-03: core tests run on the Release core build; owner amendment 2026-12-11, build-engineer session
>   16:52 EST "yes to MG-1201, narrow the core test step", confirmed in the lead session "Yes, add both": once MG-1201 is
>   merged, core-test-release runs only core., unit., regression., policy. and perf. tests; the other duplicates run in
>   test-release, and governance.qt_free_core and the configure-time mg_core link check stay).

New:

> - **Fast gate (owner decision 96, 2026-12-14: "do the slim down now and get me a gate that passes in 30 minutes,
>   im not waiting hours for the next gate"; confirmed in the lead session, "<owner's words>")**: always use
>   `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -DGATE_PRESET_FAMILY=windows-msvc-ninja -P cmake/gate.cmake` (or
>   `cmake --workflow --preset gate`). Its default steps are configure, build-release and test-product. test-product
>   runs only the product guards: the Release suite without the labels `history` and `full` (tests/gate_scope.cmake).
>   The Qt-free proof in the gate is the configure-time mg_core link-closure guard plus governance.qt_free_core,
>   build.qt_free_core_guard and build.core_only. CI keeps the Qt-free core builds, and the Debug compile check for the
>   full and the core build. The separate core steps and the full Release suite still run by name when needed (before
>   a release candidate, for example):
>   `-DGATE_STEPS=configure,build-release,test-release,core-configure,core-build-release,core-test-release`.
>   Phase-1 stopgap: CI still runs the `history` and `full` labels. In phase 2, with the owner's approval, the
>   history checks are removed outright, not kept in CI, so that any file can be edited, moved or deleted without them
>   blocking it while CI stays green.

The rest of the bullet stays, except that sentence:

Old:

> After each merge run `ctest --preset windows-msvc-release -R
>   "^(governance|docs)\." -j 8` on main.

New:

> After each merge, product guards are checked by the next gate; governance and docs checks run in CI (phase 1 only,
>   see above).

## 2. Cycle-time rule 2 (agents' targeted tests)

Old:

>   2. Owner 2026-12-07 ("Yes, targeted tests", build engineer's proposal): after their final `git merge main` agents run
>      targeted tests through the test pool instead of the full Release ctest: (a) each feature's own tests (the
>      feature regexes), (b) `^(governance|docs)\.`, (c) the tests of every area they changed (tests registered from the
>      touched tests/ subfolders, plus the CLI, MCP and studio suites when src/cli*, src/mcp or src/studio changed). The
>      batch gate is the only full run. If gate failures rise clearly above about 20% over the next two days, go back
>      to the full agent run.

New:

>   2. Owner 2026-12-07 ("Yes, targeted tests"), amended by owner decision 96 (2026-12-14): after their final
>      `git merge main` agents run targeted tests through the test pool: (a) each feature's own tests (the feature
>      regexes), (b) the tests of every area they changed (tests registered from the touched tests/ subfolders, plus
>      the CLI, MCP and studio suites when src/cli*, src/mcp or src/studio changed). When the change touches tests/,
>      cmake/ or CMake files, they also run (c) `ctest --preset agent-ninja-product`, the gate's product guards. They
>      no longer run `^(governance|docs)\.`. The gate runs the product guards. CI runs the whole suite, `history` and
>      `full` included, until phase 2. If gate failures rise clearly above about 20% over the next two days, go back
>      to the full agent run.

## 3. Speed rules: research/design-only features

Old:

>   lead gate and CI still compile Debug). Research/design-only features (no C++/CMake changes) skip native builds and
>   run only their Python checkers plus `ctest --preset windows-msvc-release -R "^(governance|docs)\."`. The core-only
>   test presets exclude the build-independent `governance.*`/`docs.*` Python checks (they run in the Release suite).

New:

>   CI still compiles Debug). Research/design-only features (no C++/CMake changes) skip native builds and tests; CI
>   runs the governance and docs checks (phase 1 only). The core-only test presets exclude the build-independent
>   `governance.*`/`docs.*` Python checks (they run in the Release suite in CI).

## 4. Build section (no change)

The commands under "## Build" stay as they are. `ctest --preset windows-msvc-release` is still the whole suite.
