---

description: "Task list for MG-639 Build cache and project count"

---

# Tasks: MG-639 Build cache and project count

**Input**: Design documents from `specs/639-mg-639-build-cache-and-project-count/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/build-interfaces.md, quickstart.md

**Tests**: Test-first (constitution V): the detection and guard tests are written and run red before the module and
the runner changes. The full Release and core Release suites are the no-behaviour-change regression.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Measuring script with host-load sampling and refusal of preset trees in scripts/build_timing.ps1 (FR-009)
- [X] T002 Before measurement at 0d8d4a91: full and core presets in fresh dirs build/mg639-before-full and build/mg639-before-core, results in .autonomy/evidence/MG-639/<stamp>-before/ (FR-010, SC-004)
- [X] T003 Before baselines: save `ctest -N` of both before trees and `mg_core_tests|mg_qt_tests|mg_studio_tests --list` of the before full tree to .autonomy/evidence/MG-639/<stamp>-before/ (FR-008)

## Phase 2: Foundational

- [X] T004 Register a new test file tests/build.cmake with one `include()` line in tests/CMakeLists.txt (merge-friendly; plan Structure Decision)

## Phase 3: User Story 1 - Fewer projects, identical results (Priority: P1) MVP

**Goal**: remove Qt code-generation helper projects from test programs that do not need them, with a guard.

**Independent Test**: project count and `ctest -N` / runner `--list` equality before vs after; suites pass.

- [X] T005 [P] [US1] Scanner fixtures in tests/fixtures/autogen_guard/ (plain.cpp none; qobject.cpp Q_OBJECT; gadget_header.cpp + gadget_header.h with Q_GADGET in the same-name header; moc_include.cpp including "moc_include.moc"; ui_include.cpp including "ui_form.h"; comment_only.cpp mentioning QObject without macros)
- [X] T006 [US1] Guard test tests/cmake/autogen_guard_test.cmake (cmake -P: expected need/no-need per fixture) registered as `build.autogen_guard` in tests/build.cmake; run red (helper missing) and log to .autonomy/evidence/MG-639/red-phase.log
- [X] T007 [US1] Implement `mg_sources_need_autogen(<out> <base-dir> <sources>...)` in tests/cmake/MidiGenesisTestRunners.cmake (FR-006)
- [X] T008 [US1] `mg_test_program` sets AUTOMOC/AUTOUIC/AUTORCC OFF on each program right after add_library; runners get the same OFF; signature unchanged (FR-005, FR-007)
- [X] T009 [US1] `mg_finalize_test_runners` guard: for Qt programs (level >= 1) with AUTOMOC OFF, fail with the contract message naming program, runner, file and fix (FR-006); for Qt-free programs (level 0) force AUTOMOC/AUTOUIC/AUTORCC OFF even if set (FR-005, analyze finding I1)
- [X] T010 [US1] Reconfigure the slot trees (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`) after merging main, build Release and core Release with -j 8 at below-normal priority (lead policy 2026-12-03), run `ctest -R "^build\."` in both (green)
- [X] T011 [US1] After project counts and equality: `ctest -N` and runner `--list` diffs vs the before files, saved to .autonomy/evidence/MG-639/<stamp>-after/ (SC-001, SC-002)

## Phase 4: User Story 2 - Compiler cache when installed (Priority: P2)

**Goal**: optional sccache use only via supported launchers, never downloaded.

**Independent Test**: `build.compiler_cache` covers all five statuses; real trees report `absent`.

- [X] T012 [US2] Cache test tests/cmake/compiler_cache_test.cmake (cmake -P scenarios: disabled; absent with MG_SCCACHE_PROGRAM NOTFOUND and empty search path; present+Ninja with a labelled stub file -> active, launcher set for C and CXX, MSVC debug format `$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>`; present+user debug format kept; present+Visual Studio -> unsupported-generator, no launcher; user launcher -> user-launcher unchanged) registered as `build.compiler_cache` in tests/build.cmake; run red first (module missing), log appended to red-phase.log
- [X] T013 [US2] Implement cmake/MidiGenesisCompilerCache.cmake: option `MIDIGENESIS_COMPILER_CACHE` (default ON), `find_program(MG_SCCACHE_PROGRAM NAMES sccache)`, status `MG_COMPILER_CACHE_STATUS` in {disabled, user-launcher, absent, unsupported-generator, active}, status message; never runs the program (FR-001..FR-004, FR-012)
- [X] T014 [US2] Include the module in CMakeLists.txt after `project()` and before any target; reconfigure; check `MG_COMPILER_CACHE_STATUS=absent` in both slot caches; add a status assertion of the real tree to the test (VS generator never `active`)

## Phase 5: User Story 3 - Measured before/after timings (Priority: P2)

**Goal**: recorded timings with conditions.

**Independent Test**: JSON files contain every step with exit code, seconds and host load.

- [X] T015 [US3] After measurement on the feature head: same script and steps, fresh dirs build/mg639-after-full and build/mg639-after-core (-j 8, below-normal, CL_MPCount 8), results in .autonomy/evidence/MG-639/<stamp>-after/ (FR-010, SC-004)
- [X] T016 [US3] Summary .autonomy/evidence/MG-639/README.md: table of before/after per step with load and concurrency, project counts, equality proof, suite results, limitations (loaded host; idle 500 s comparison open for the lead; cache-present path stub-only) (FR-013)

## Phase 6: Polish & Cross-Cutting

- [X] T017 [P] Document the cache option, statuses, generator limit, /Z7 vs /Zi, code-generation default and the guard, and the measuring script in docs/guides/build.md (FR-011)
- [X] T018 Full Release ctest on the after measurement tree (build/mg639-after-full) and core Release ctest on the after core tree and the slot core tree, plus `^(build|governance|docs)\.` on the slot Release tree after the final merge of main; logs to .autonomy/evidence/MG-639/ (SC-003)
- [X] T019 Remove the measurement build dirs build/mg639-* (feature-owned, gitignored); leave the slot clean and committed

## Phase 7: Lead scope addition (parallel compile within projects) and policy change

- [X] T020 Multi-ToolTask settings in mg_apply_flags with option MIDIGENESIS_VS_PARALLEL_COMPILE and cache MIDIGENESIS_VS_COMPILE_PROCESSES in cmake/MidiGenesisCompilerFlags.cmake (FR-014)
- [X] T021 Test build.parallel_compile (tests/cmake/parallel_compile_test.cmake, registered in tests/build.cmake for Visual Studio generators) checking the generated mg_core project, incl. negative runs (FR-014)
- [X] T022 Qt code generation off for every target that links no Qt in cmake/MidiGenesisAutogen.cmake, called at the end of CMakeLists.txt (FR-016)
- [X] T023 Measuring script: below-normal priority, -j 8 default, touch-ast step (include/midigenesis/mgl/ast.h), -Config/-Target/-SourceRoot/-ConfigureArgs in scripts/build_timing.ps1; re-measure before at 0d8d4a91 from a local clone build/b0 (full, core; the Debug mg_core subset was cancelled by the owner rule of 2026-12-03: no Debug core builds outside CI) (FR-015)
- [X] T024 After measurements with the same steps (full, core), plus a cold Release mg_core build (core-release preset) with Multi-ToolTask ON and with MIDIGENESIS_VS_PARALLEL_COMPILE=OFF to isolate its effect on the critical path (FR-015)
- [X] T025 Test scripts print OK only when no check failed (SEND_ERROR does not stop -P scripts; PASS_REGULAR_EXPRESSION would otherwise hide failures) in tests/cmake/*_test.cmake

## Optional real validation (not performed here)

- An idle-machine rerun of `scripts/build_timing.ps1 -Steps ctest` by the lead, compared with the 500 s baseline.
- A real sccache run with a Ninja configure on a machine where sccache is installed (not installed on this host).

## Dependencies & Execution Order

- T001 -> T002 -> T003 (before measurements must finish before any CMake/source edit).
- T004 -> T005..T009 (US1) and T012..T014 (US2); US1 and US2 touch different files and can be implemented in either order.
- T010/T011 after T009 and T014; T015 after T014; T016 after T015; T018 after T014; T019 last.

## Parallel Opportunities

- T005 fixtures and T017 documentation are independent of the CMake edits.
- Measurement steps are serialized (one build at a time from this slot) to keep the pairs comparable.

## Implementation Strategy

MVP is US1 (project count with identical behaviour); US2 adds the optional cache; US3 records the evidence.

## Requirement map

| Requirement | Tasks / tests |
|---|---|
| FR-001..FR-004 | T012-T014, `build.compiler_cache` |
| FR-005..FR-007 | T005-T009, `build.autogen_guard`, T010 |
| FR-008 | T003, T011, T018 |
| FR-009, FR-010, FR-013 | T001, T002, T015, T016 |
| FR-011 | T017 |
| FR-012 | T013 (no execution), T018 (unchanged suites) |
