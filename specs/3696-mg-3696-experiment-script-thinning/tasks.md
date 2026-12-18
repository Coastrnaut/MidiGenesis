# Tasks: experiment.py row helpers behind the review server (MG-3696, slice 1)

**Input**: specs/3696-mg-3696-experiment-script-thinning/ (spec.md, plan.md, research.md, data-model.md,
contracts/review-serve-rows.md, quickstart.md)

**Tests**: the spec requires them: an equivalence fixture (FR-005) and a hand-checked run (FR-006).

## Phase 1: Setup

- [x] T001 Write the planted cases and the `--record OLD_DIR` mode in scripts/experiments/review/tests/rows_equiv_test.py. Cover all 13 helpers' normal paths, alias rows, pending, failed and invalid priors, tied sort keys, every require failure and a missing key (FR-005).
- [x] T002 Record the old answers from the base revision's experiment.py into scripts/experiments/review/tests/rows_equiv.expected.json, naming the base revision (FR-005, D6).

## Phase 2: Foundational

- [x] T003 Add the Python-semantics utilities (truthy, pyEqual, isTrue, number arithmetic, pyStr) and an ordered answer writer to tools/evidence/experiment_rows.cpp, declared in tools/evidence/experiment_rows.h, and add the file to tools/evidence/CMakeLists.txt (D2, D3, FR-007).
- [x] T004 Dispatch the `rows.*` ops in tools/evidence/review_serve.cpp. The old exceptions come back as {"raises": ...} answers, which the experiment.py wrapper raises, so review_evidence.py stays unchanged (its sha256 is in result.json's rule_hashes) (D4).

## Phase 3: User Story 1 - pure row helpers run in C++ (P1)

**Goal**: the 13 helpers compute in C++, and experiment.py keeps one-line wrappers.
**Independent test**: core.experiment_rows_equiv passes against the fixture; test_experiment and card_test pass unedited.

- [x] T005 [US1] Implement routes, observed, conditions, choose and account in tools/evidence/experiment_rows.cpp, in the old evaluation order and with the old messages (FR-001, FR-003, FR-007).
- [x] T006 [US1] Implement check_groups, group_results, record, link_records, key_status, term_values, term_points and bundle_fields in tools/evidence/experiment_rows.cpp (FR-001..FR-003).
- [x] T007 [US1] Replace the 13 helper bodies in scripts/experiments/review/experiment.py with wrappers over `_rows(op, ...)`. Return a set for observed and bundle_fields, a tuple for conditions and choose, and the caller's own objects for routes and link_records records. conditions sends only the dependency rows and their alias targets (FR-002, FR-004, D5).
- [x] T008 [US1] Register core.experiment_rows_equiv in tests/cli/CMakeLists.txt with MG_BIN_DIR set to the mg_evidence folder, then build and run it (SC-001).
- [x] T009 [US1] Hand-check the planted funk-002 run, old against new on the same binaries, with the workspace path and the FR-006 time fields masked. Record both digests below (FR-006, SC-003, SC-005).

## Phase 4: Polish

- [x] T010 Run the targeted tests unchanged: core.experiment_*, cli.experiment_*, the review cli tests, mcp.chart_cli_parity, and agent-ninja-product because tests/ and CMake changed (SC-002).
- [x] T011 Measure the lines taken out of experiment.py, which must be at least 140 removed and 90 net (SC-004). Note the kept-in-Python table as still current (FR-008).

## T011 record

- experiment.py: 145 lines removed and 53 added (92 net), against the base revision b9de69717. SC-004 is met as
  restated: at least 140 removed and 90 net.
- The kept-in-Python table (FR-008) is still current: scaffold, step_edits, scaffold_main, expand and run go to
  MG-3697, edit_fields goes to MG-3699, and category stays.
- The equivalence test covers 101 planted cases.

## T010 record

- Targeted tests: 31/31 pass, unchanged. These include mcp.chart_cli_parity, every core.experiment_* test,
  cli.experiment_atomic_bundles, cli.chart_score_batch, cli.morph_score_batch, cli.events, cli.chart_accept and the
  industrial and sound tests.
- agent-ninja-product: 2373/2375 pass. Two tests failed:
  - governance.r6_test_honesty: rows_equiv was registered as passing on an output pattern. It now passes on exit
    status.
  - cli.midi_export.no_program_changes: generator code this feature does not touch. It passed on the rerun.
  Both pass on the rerun.
- After merging proto/1217 34cd0363b, the targeted tests passed again: 32/32, including the new
  core.experiment_receipts.

## T009 record (hand check, 2026-12-18)

- **Inputs**: the funk-002 dev fixture, with nine choices covering:
  - an alias (`same`) and a control (`ctl`);
  - rounds 1-3 with `when` conditions: three skipped, and one satisfied with `r2a` scored;
  - linked group g1, plus a `top` of 3.
- **How it ran**: both sides used the same slot binaries, in the same folder (%TEMP%/mg3696). The old side was the
  base revision's review package (git archive with the checkout's line endings); the new side was this branch.
- **First check**, against base b9de69717:
  - raw sha256: stdout old 7ee391635a25e456... and new ba7c7cf952d92738...; result.json old d1ef1379e855945f...
    and new 9e5edf61eec5d6f1...;
  - masked: stdout d327687175f7b2e1... and result.json 44032de22fdc868e... on both sides;
  - all 67 workspace files equal.
- **Repeated after merging proto/1217 34cd0363b** (MG-3650 receipts added):
  - raw sha256: stdout old 5bc3dda29a9b3f77... and new c884ab7607ae949c...; result.json old fa17f5e1bff64373...
    and new 1a4bacb5df805536...;
  - masked: stdout c2308c2baeef6576... and result.json d71e4b7678fd021c... on both sides;
  - all 69 workspace files equal, including the receipt and the report copy.
  The fixture was re-recorded from 34cd0363b, and all 101 answers are unchanged.
- **Result**: identical apart from the FR-006 fields. review_evidence.py's sha256 in rule_hashes is equal.

## Dependencies

T001 → T002 (record before any helper body changes) → T003 → T004 → T005/T006 → T007 → T008 → T009 → T010 → T011.
T005 and T006 touch the same file, so they run one after the other.

## Implementation strategy

US1 is the whole slice. The fixture is recorded first, so the old answers are fixed before any Python is replaced.
