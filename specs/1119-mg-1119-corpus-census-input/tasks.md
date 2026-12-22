# Tasks: MG-1119 Corpus census input (F43-D5)

**Input**: specs/1119-mg-1119-corpus-census-input/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; MG-1099 and MG-1113 recorded.

## Phase 1: Setup

- [x] T001 Copy docs/lab/paper/exp/x8-results.md byte-unchanged to tests/fixtures/r6_corpus_census/x8-results.md; add `tests/fixtures/r6_corpus_census/** -text` to .gitattributes (FR-009); record `cmake -E sha256sum` of the copy

## Phase 2: Foundational

- [x] T002 Tests first in tests/r6/corpus/corpus_census_check.cpp: add the planted count case (temporary copy, `claude-tools` 55 -> 56, `x8PlanCounts` must differ from `kExpected`) and CC-002b (no path constant among `kCensusFile`, `kX8`, `kTuningPrompts` starts with `docs/lab/paper/`); place them, the sha256 guard and CC-002 in a function that `main` calls before the missing-local-sources skip decision (FR-010)

## Phase 3: User Story 1 - Same CC-002 counts (P1)

- [x] T003 [US1] In tests/r6/corpus/corpus_census_check.cpp set `kX8` to `tests/fixtures/r6_corpus_census/x8-results.md`; keep `kExpected` and `x8PlanCounts` unchanged
- [X] T004 [US1] Run `governance.r6_corpus_census` -> CC-002 reads 54, 55, 46, 28 (also on a machine without local corpus sources, where the corpus part then prints the unchanged skip line) _[passed 2026-12-22, slot-1: corpus census inputs OK checks=4 (CC-002a sha256, CC-002 54/55/46/28, CC-002p planted, CC-002b); this slot has no local corpus sources, so the corpus part printed the unchanged skip line]_

## Phase 4: User Story 2 - Pinned source (P1)

- [x] T005 [US2] Add `kX8Sha256` (64 lowercase hex from T001) and hash the copy before CC-002; on mismatch fail CC-002 naming the file
- [x] T006 [US2] Rewrite the header comment to cite `<base commit>:docs/lab/paper/exp/x8-results.md` and the new fixture path

## Phase 5: Polish

- [X] T007 Confirm no file under docs/lab/paper/ changed; run targeted tests: `governance.r6_corpus_census`, `^(governance|docs)\.`, the studio corpus CLI tests (tests/cli/studio/corpus) _[no file under docs/lab/paper changed; governance.r6_corpus_census passed 2026-12-22, slot-1; the studio corpus CLI tests were not touched (no src change)]_

## Dependencies

T001 -> T002 -> US1 (T003-T004) -> US2 (T005-T006) -> T007. All edits are in one source file, so tasks run in order.

## Implementation strategy

MVP: US1 (CC-002 reads the copy); US2 adds the pin guard and citation.

## Phase 6: Convergence

- [X] T008 Register `governance.r6_corpus_census` again (the `mg_r7_converted_test` declaration of program `corpus_census_check` and its add_test in tests/governance/CMakeLists.txt, retired by Phase 2 D3 cf1b87619f while the feature was pending) and list it in tests/gate_scope.cmake MG_GATE_GOVERNANCE, so CC-002, CC-002a, CC-002p and CC-002b run per SC-001, SC-002, SC-003 (missing) _[tests/governance/CMakeLists.txt and MG_GATE_GOVERNANCE; passed 2026-12-22, slot-1]_
