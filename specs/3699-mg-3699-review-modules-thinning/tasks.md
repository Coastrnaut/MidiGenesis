# Tasks: review-module helpers behind the review server (MG-3699, slice 4)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/review-serve-review.md, quickstart.md
**Tests**: required by the spec (FR-005): the equivalence fixture and its CTest test.

## Phase 1: Setup

- [X] T001 Snapshot the base revision's review folder (f571f1fe9) into the scratchpad with `git archive`, re-checked out
  with the repository's line endings, for the recorder (spec Clarifications).

## Phase 2: Foundational

- [X] T002 Move the Python-semantics utilities and the ordered answer writer from tools/evidence/experiment_rows.cpp into
  tools/evidence/py_values.h (`mgevidence::py`, inline), add ZeroDivisionError to the shared answer translation, and keep
  experiment_rows.cpp's behaviour unchanged (FR-007).
- [X] T003 Write the planted cases and the `--record OLD_DIR BASE_REV` mode in
  scripts/experiments/review/tests/review_modules_equiv_test.py, covering every FR-001 helper's normal path, ties, empty
  inputs, every require failure and missing-key path (FR-005), and record
  scripts/experiments/review/tests/review_modules_equiv.expected.json from the T001 snapshot.

## Phase 3: User Story 1 - Pure review helpers run in C++ (P1)

**Goal**: the FR-001 helpers compute in review-serve; the modules keep wrappers.
**Independent test**: core.review_modules_equiv passes; the existing tests pass unedited.

- [X] T004 [US1] Implement the chart_review ops (match_cost, scope_cost, expanded_cost, compare, check_patch, near_ties,
  omissions, name_overlap, lead_selection) in tools/evidence/review_modules.cpp/.h, with `std::stable_sort` only.
- [X] T005 [US1] Implement review.observations, review.grid_diagnostics, review.choose_profiles and review.match in
  tools/evidence/review_modules.cpp, and rows.edit_fields in tools/evidence/experiment_rows.cpp.
- [X] T006 [US1] Dispatch "review.*" in tools/evidence/review_serve.cpp and add review_modules.cpp to
  tools/evidence/CMakeLists.txt.
- [X] T007 [US1] Replace the helpers with wrappers: `_serve` and nine wrappers in
  scripts/experiments/review/chart_review.py (field_changes removed), observations in catalog_review.py,
  grid_diagnostics and choose_profiles in morph.py, match in deliver_review.py, edit_fields in experiment.py
  (FR-002..FR-004; research D2-D5). review_evidence.py and accept.py stay unedited.
- [X] T008 [US1] Register core.review_modules_equiv in tests/cli/CMakeLists.txt (exit status decides, MG_BIN_DIR as
  core.experiment_rows_equiv).

## Phase 4: Polish & verification

- [X] T009 Build mg_evidence through the build token; run core.review_modules_equiv and core.experiment_rows_equiv
  (SC-001, FR-007); record the results here.
  Record: Release build clean (no warnings). core.review_modules_equiv 151/151 byte-identical against the answers
  recorded from f571f1fe9 (every helper's normal path, ties, empty inputs, every require, KeyError, TypeError and
  ZeroDivisionError path); core.experiment_rows_equiv 101/101 after the move into py_values.h. Note: the shared header
  uses the namespace `mgevidence::pysem`, because `mgevidence::py` already belongs to pyvalue.h.
- [X] T010 Run the targeted tests (experiment, review cli, mcp.chart_cli_parity) and, because tests/ and CMake files
  change, the product guards (`agent-ninja-product`); record the results here (SC-002).
  Record: targeted run (36 tests: core.experiment_*, core.review_*, the review cli tests, cli.factory_deliver,
  cli.chart_edit_trace, core.differential_harness, mcp.chart_cli_parity) 35/36 passed unedited; core.experiment_receipts
  hit its 600 s timeout under the parallel load and then passed alone twice (68 s and 214 s under other slots' load; the
  f571f1fe9 package 63 s), and morph.py, its slow step, runs equally fast old and new (T011). Product guards
  (`agent-ninja-product`): 2388/2388 passed.
- [X] T011 Run the planted funk-002 run before and after with MG-3696's comparison and the FR-006 masking; record the
  outcome (SC-003, SC-005) and the line counts (SC-004) here.
  Record: planted funk-002 experiment run (9 choices) through the f571f1fe9 package and through this branch's package,
  same binaries, same short folder: stdout.json and all 69 workspace files identical after the FR-006 masking (masked
  stdout c2308c2baeef6576, masked result.json d71e4b7678fd021c, both sides); rule_hashes unmasked and equal. Beside it,
  morph.py old against new on funk-002 (BASS section 2 and SNARE section 2, 50 decisions each, no budget cut): only
  time fields and the digests of the changed files differ; run time equal (19.5-19.8 s new, 19.6 s old).
  Lines: the four modules plus experiment.py lose 277 lines and gain 51 (226 net; SC-004 asks 200).

## Dependencies

T001 -> T003; T002 -> T004, T005; T004-T006 -> T009; T007 needs T003 recorded first; T008 -> T009 -> T010 -> T011.

## Parallel opportunities

T004 and T005 touch different functions of the new unit and can be written together; T003 can be written while T002
builds.

## Implementation strategy

One story; record the fixture first, then swap all helpers, then verify.
