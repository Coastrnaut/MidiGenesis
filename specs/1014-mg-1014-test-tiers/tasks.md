# Tasks: Test tiers T0-T3 with full gate and extended presets (MG-1014)

**Input**: Design documents from `specs/1014-mg-1014-test-tiers/` (plan.md, spec.md, research.md, data-model.md,
contracts/tiers.md, quickstart.md)

**Tests**: Requested (test-first). Each check script is written first and must fail before the code it guards exists.

**Start condition**: Phases 2-6 start only after the lead reports MG-1007 done. Builds and tests only through the
token wrappers (`cmake -P cmake/msvc_env.cmake -- cmake [-DPOOL=test] -DMODE=try -P cmake/build_token.cmake -- ...`),
`-j 8` builds, ctest `-j 4 --timeout 900`, no full ctest, no core presets.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Merge nothing; confirm the lead's MG-1007-done message is received and record its SHA in the commit message of T002 (no file change; gate for Phase 2)

## Phase 2: Foundational (test-first checks)

- [X] T002 [P] Write tests/cmake/tiers_test.cmake per contracts/tiers.md (`-DSOURCE -DWORK -DCXX [-DMAKE_PROGRAM -DGENERATOR -DBUILD_DIR]`): planted Ninja project that includes `${SOURCE}/tests/tiers.cmake` and refusal cases T1 missing DISPOSITION for extended, T2 unregistered non-CONDITIONAL entry, T3 duplicate entry, T4 test in two primary tiers, T5 label `paid`, T6 `mg_tier_unavailable` without REASON or FOLLOWUP (each must stop configure with an error starting `tiers:` and naming the test); a clean planted project whose labels are read back with `ctest --show-only=json-v1` (unlisted test -> `tier_gate`; `governance.x` -> `tier_gate;tier_fast`; CONDITIONAL absent entry skipped); a planted test with argument `real_validation` refused by cmake/tier_manifest.cmake; with BUILD_DIR, run cmake/tier_manifest.cmake on the real tree and require `tiers: OK` with extended=0, release=0 and gate=all; print `tiers_test: OK`, `SKIPPED:` when no Ninja or compiler
- [X] T003 [P] Write tests/cmake/tier_gate_test.cmake: planted project with `governance.fast_ok` (passes), `core.critical` (always fails, unrelated), `core.flaky` (fails on first run, passes on second using a counter file under WORK) and `mg_tier_unavailable(sanitizer.asan REASON "no ASan runtime on this host" FOLLOWUP MG-1094)`; AC05: `ctest -L ^tier_fast$` passes and does not run core.critical; `ctest -L ^tier_gate$ --repeat until-pass:2` fails naming core.critical; its output saved as `<run>/test-release.log` and the `_gate_known_flaky` function text read from cmake/gate.cmake is evaluated (cmake_language(EVAL CODE)) on that folder; `known-flaky.txt` must list core.flaky and not core.critical; AC06: `ctest -L ^tier_extended$` reports sanitizer.asan as Not Run (Disabled), passed count 0 for it, and `<build>/tiers/unavailable.txt` holds its reason and MG-1094; print `tier_gate: OK`
- [X] T004 Register build.tiers and build.tier_gate in tests/build.cmake (same argument style as build.core_only; PASS_REGULAR_EXPRESSION `tiers_test: OK` / `tier_gate: OK`, SKIP_REGULAR_EXPRESSION `SKIPPED:`, TIMEOUT 900) and run both through the build token before tests/tiers.cmake exists; record the expected failures in a test-first log under the TEMP folder

## Phase 3: User Story 1 - one tier per test, gate runs everything (P1)

**Goal**: every test labelled; gate == all; refusals. **Independent test**: build.tiers.

- [X] T005 [US1] Create tests/tiers.cmake: `mg_tier_entry(<test> TIER <fast|extended|release> [DISPOSITION <id>] [CONDITIONAL])` ("DISPOSITION (string, required for extended and release)"), `mg_tier_unavailable(<name> REASON <text> FOLLOWUP <id>)` (disabled test `${CMAKE_COMMAND} -E false`, labels `tier_extended;tier_unavailable`, line `<name>\t<reason>\t<followup>` in `<build>/tiers/unavailable.txt`), and a deferred pass `cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg_tiers_apply)` that walks SUBDIRECTORIES from the top, APPENDs labels (existing labels kept), applies the `^(governance|docs|build)\.` fast rule, and raises `tiers:` FATAL_ERRORs for the six refusals; empty map at delivery
- [X] T006 [US1] Add `include("${CMAKE_CURRENT_SOURCE_DIR}/tiers.cmake")` as the last line of tests/CMakeLists.txt (after windows_only.cmake)
- [X] T007 [US1] Create cmake/tier_manifest.cmake per contracts/tiers.md (`-DBUILD_DIR [-DCONFIG] -DOUT`): one `ctest --show-only=json-v1`, files `tier-all.txt` and `tier-<t>.txt` (header `tier <t> config <cfg> count <n>`), refusals (no/two primary tiers, fast without gate, argument `real_validation`, gate != all while extended and release are empty), verdict line `tiers: OK gate=.. fast=.. extended=.. release=.. all=..`

## Phase 4: User Story 2 - full gate catches what fast misses (P1, R8F26-AC05)

**Independent test**: build.tier_gate (AC05 part).

- [X] T008 [US2] Make build.tier_gate's AC05 part pass with T005 in place (no gate.cmake change; fix only the check or tiers.cmake)

## Phase 5: User Story 3 - unavailable extended checks (P2, R8F26-AC06)

- [X] T009 [US3] Make build.tier_gate's AC06 part pass (Not Run (Disabled), unavailable.txt line, T6 refusal in build.tiers)

## Phase 6: User Story 4 - tier presets (P2)

- [X] T010 [US4] Add test presets to CMakePresets.json: `agent-ninja-tier-{fast,gate,extended,release}` inheriting `agent-ninja-release`, `windows-msvc-tier-*` inheriting `windows-msvc-release`, `windows-msvc-ninja-tier-*` inheriting `windows-msvc-ninja-release`; `filter.include.label` `^tier_<t>$`; extended and release `execution.noTestsAction: ignore`, fast and gate `error`
- [X] T011 [US4] Reconfigure (`cmake --preset windows-msvc-ninja`), build (`agent-ninja-release`, token), and list `ctest --preset agent-ninja-tier-{fast,gate,extended,release} -N` counts; run cmake/tier_manifest.cmake on build/windows-msvc-ninja and keep the manifests under the TEMP folder; `ctest --list-presets` must list all 12 tier presets (the VS-family presets are not run by agents)

## Phase 7: Polish & cross-cutting

- [X] T012 Targeted ctest through the test token: `^build\.` plus `^(governance|docs)\.` (`-j 4 --timeout 900`), including governance.r7_linux_presets and governance.r7_fp_flags; known round8/integ failures (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak) ignored
- [X] T013 SC-006: compare `ninja -t commands` of the agent build before and after (base = the commit just before T005's commit, so MG-1011..1013 changes are excluded) and record "0 compile/link changes"; confirm no file under .github/workflows changed and no custody path was read (FR-011, FR-012)
- [X] T014 Tick tasks, commit, then run /speckit-converge

## Dependencies

- T001 gates everything after it. T002 and T003 are parallel; T004 after both. T005 -> T006 -> T007 (US1).
- US2 (T008) and US3 (T009) after T005; US4 (T010-T011) after T007. Polish last.

## Parallel examples

- T002 and T003 (different new files).
- T008 and T009 touch the same check script: sequential.

## Implementation strategy

MVP = US1 (labels, refusals, manifest with gate == all). Then AC05/AC06 checks, then presets. Membership stays unchanged
throughout; any non-gate entry waits for X06 and the OD-R8-15 audit.

## Phase 8: Convergence

- [X] T015 Add `SKIP_REGULAR_EXPRESSION "SKIPPED:"` to build.tiers and build.tier_gate in tests/build.cmake, and make tests/cmake/tiers_test.cmake and tests/cmake/tier_gate_test.cmake print `SKIPPED:` (never `OK`) when no generator can configure the planted LANGUAGES NONE project; record that -DCXX/-DGENERATOR are not needed (no compiler is used) per contracts/tiers.md Checks and T002/T004 (partial)
