# Tasks: Grammar-based sentence generator and fuzz harness (MG-726, R6-167)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/grammar-fuzz.md](contracts/grammar-fuzz.md)
**Tests**: required (test-first): `core.r6_mgl_grammar_fuzz`, `core.r6_mgl_grammar_fuzz_coverage`, `core.r6_mgl_grammar_fuzz_planted`.

## Phase 1: Setup

- [X] T001 Register the three tests in tests/core/CMakeLists.txt (mg_core_tests programs from tests/r6/mgl/fuzz/, PASS_REGULAR_EXPRESSION `<program>: OK`, every preset) (src/mgl/grammar_fuzz.cpp is picked up by the mg_core source glob; no list edit)

## Phase 2: Foundational

- [X] T002 Declare the API in include/midigenesis/mgl/grammar_fuzz.h: `GrammarFuzzOptions` (seed 20261203, k 50, mode coverage | uniform, maxDepth 6, maxBytes 4096, maxCases 20000, caseSoftSeconds 2.0, robustness, productions, parseFaultHook), `FuzzCase`, `GrammarFuzzFinding`, `GrammarFuzzReport` (reportJson(withTimings=false), timingsJson(), caseListText()), `mutationClasses()`, `runGrammarFuzz`
- [X] T003 Implement the rhs parser (Seq, Alt, Opt, Rep, Term; alternative ids `<production>#<n>` pre-order) and the expander (coverage-guided Alt with backtracking, once/once_per_document scopes, depth and size limits, terminal pools) in src/mgl/grammar_fuzz.cpp

## Phase 3: User Story 1 - coverage of every production (P1)

**Independent test**: `core.r6_mgl_grammar_fuzz_coverage`.

- [X] T004 [P] [US1] Write tests/r6/mgl/fuzz/grammar_fuzz_coverage_check.cpp: default run (seed 20261203, k 50, valid only): production and alternative coverage 1.0, every count >= 50, no finding (no disagreement, bounded failure or stability finding); a table copy with an orphan production reports it uncovered (< 1.0); `--sample` prints a k = 2 report
- [X] T005 [US1] Implement the driver (least-covered production first), the runner (checkInput with the hook-aware parse stage, then parse/preview/lint/compile diagnostics), disagreement and stability checks (rerun, extra spaces, blank line, `//` comment line) and coverage in src/mgl/grammar_fuzz.cpp

## Phase 4: User Story 2 - labelled invalid cases, determinism, size and time (P1)

**Independent test**: `core.r6_mgl_grammar_fuzz`.

- [X] T006 [P] [US2] Write tests/r6/mgl/fuzz/grammar_fuzz_check.cpp: invalid mode, k 50 per class: every class has >= 50 cases and 0 expectation findings; each class's expected code is listed in its host production's published codes or follow; two runs with the same seed (k 5) give byte-identical case lists and reports; every case has bytes > 0 and a time; a different seed gives a different case list
- [X] T007 [US2] Implement the 10 mutation classes and their labels, report JSON, case list text and timings in src/mgl/grammar_fuzz.cpp

## Phase 5: User Story 3 - planted fault (P1)

**Independent test**: `core.r6_mgl_grammar_fuzz_planted`.

- [X] T008 [P] [US3] Write tests/r6/mgl/fuzz/grammar_fuzz_planted_check.cpp: run without hook (k 10) and pick the rarest alternative; with a hook throwing for cases containing it, an exception finding in stage parse names such a case; without the hook 0 exception findings; the run completes
- [X] T009 [US3] Wire `parseFaultHook` into the guarded parse stage of the runner in src/mgl/grammar_fuzz.cpp

## Phase 6: Polish & cross-cutting

- [X] T010 Re-run `cmake --preset windows-msvc-ninja`, build agent-ninja-release (build token), count check (Total Tests: 3), run the named tests; commit tests/r6/mgl/fuzz/report-sample.json from `--sample`
- [x] T011 Write evidence under .autonomy/evidence/MG-726/ (command, exit code, log sha256, revision)
- [x] T012 Checklist count 0, full Release ctest after the final main merge (group run), final report (P9)

## Dependencies

T001, T002 -> T004, T006, T008 (tests) -> T003 -> T005 -> T007 -> T009 -> T010 -> T011 -> T012.

## Parallel example

T004, T006, T008 (different files).

## Implementation strategy

MVP is US1 (derivation and coverage); US2 adds labels on the same runner; US3 adds the hook.
