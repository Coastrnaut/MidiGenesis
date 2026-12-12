# Contract: build options and checks (MG-1013)

## Configure refusals
- tests ON, tools OFF -> FATAL_ERROR text contains `MIDIGENESIS_BUILD_TESTS needs MIDIGENESIS_BUILD_TOOLS`.
- tests ON, research tools OFF -> `MIDIGENESIS_BUILD_TESTS needs MIDIGENESIS_BUILD_RESEARCH_TOOLS`.

## build.core_only (`cmake -DSOURCE= -DWORK= -DGENERATOR= -DCXX= [-DMAKE_PROGRAM=] [-DFULL=ON] -P core_only_test.cmake`)
- Configures SOURCE with Qt OFF, tests OFF, Python lookups disabled in WORK/a and WORK/bb-second; reads each build's
  target list (`cmake --build <dir> --target help` for Ninja, or the file API codemodel) -> requires mg_core,
  mg_ledger, mg_repo_check, mg_evidence; refuses any target named mg_*_tests or test_*.
- Tool path: each tool's output path (from the codemodel `artifacts`) lies under its own binary dir.
- Configure inputs (CMake file API cmakeFiles-v1) of A and B: every input under docs/ is on the pending list (catches
  globbed inputs that vanish silently, such as the icons).
- Docs-absent: copies the inputs (spec Clarifications) to WORK/src-nodocs, configures; every `docs/` path in the
  configure output must start with a pending-list entry; prints `pending docs read: <path>` per hit.
- With research OFF: mg_evidence absent, mg_ledger present.
- Output: `core_only: OK` (pass) or `core_only: FAIL <reason>`; `SKIPPED: ...` when no generator/compiler.
- FULL=ON: builds mg_core, mg_ledger, mg_evidence in both dirs, runs `mg_ledger --help` and `mg_evidence --help`
  (exit 0), prints `core_only full build: OK`.

## build.oracle_warnings
- Planted: P-W oracle with unused local -> build fails, log contains the warning (C4189 on MSVC, -Wunused on GCC/Clang).
- Clean oracle builds; its `.targets` link closure has no mg_ item.
- Output `oracle_warnings: OK`.

## build.incremental_graph
- I1 touched leaf.cpp -> planned outputs == {leaf object, libleaf, app_a, app_b}.
- I2 touched shared.h -> planned objects == {leaf.cpp.obj, app_a.cpp.obj} (+ relinks).
- I3 deleted app_b output -> plan contains app_b only.
- I4 no change -> plan empty (`ninja: no work to do`).
- G1 file API codemodel of a configure-only real tree (tests OFF, Qt as in the build under test): no target defined at
  the top level or under src/ depends on a target defined under tools/. Planted: a src/ program linking a tools/
  library must be found.
- G2 dep-graph `--changed tools/evidence/canonjson.h`: every target in the `changed` line is a tools/ target.
- Output `incremental_graph: OK`.

## build.option_split_fp
- F1 planted `-ffast-math` in the oracle warning helper -> r7 scan fails; F2 planted `/fp:fast` in the tools block of
  CMakeLists.txt -> fails; F3 planted `-ffast-math` in the MG-1012 repro block -> fails; F4 planted `/fp:fast` in the research-tools
  block of tools/CMakeLists.txt -> fails; clean copy passes.
- Output `option_split_fp: OK (4 planted refused, clean accepted)`.
