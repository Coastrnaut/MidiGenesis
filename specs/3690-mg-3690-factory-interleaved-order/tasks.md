# Tasks: Interleaved, order-seeded factory runs (MG-3690)

**Input**: Design documents from `specs/3690-mg-3690-factory-interleaved-order/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/interleave-cli.md, quickstart.md

## Phase 1: Setup

- [X] T001 Register CTest `core.factory_interleave` (mg_core_tests program `factory_interleave_check`, pass pattern "factory_interleave_check: OK", TIMEOUT 300) in tests/core/CMakeLists.txt, with the check source tests/core_standalone/factory_interleave_check.cpp

## Phase 2: Foundational

- [X] T002 Declare in include/midigenesis/ai/factory.h: kInterleaveSchema "mg.factory.interleave/1", kOrderSchema "mg.factory.order/1", struct InterleaveRun {name, arm, pool, run}, struct Interleave {orderSeed, runs, file, sha256}, struct OrderPosition {position, run, cell}, readInterleave(file), makeOrder(seed, pairs), orderSha256(seed, positions); RunOptions::onlyCell (std::optional<int>) and RunOptions::interleave (Json pin, null by default)
- [X] T003 Implement readInterleave in src/ai/factory/factory_interleave.cpp: exactly {schema, order_seed, runs}; "order_seed" a whole number 0..2^63-1; "runs" 2..16 of exactly {name, arm, pool, run}; name "[A-Za-z0-9_-]{1,64}" unique; run unique; paths relative to the plan file; else factory.interleave
- [X] T004 Implement makeOrder (SplitMix64 stream from the seed, Fisher-Yates from the last index down, j = next() % (i+1)) and orderSha256 (sha256 of canonical JSON {order_seed, positions}) in src/ai/factory/factory_interleave.cpp

## Phase 3: User Story 1 - Plan the order (P1)

- [X] T005 [US1] planRun takes the interleave pin from RunOptions (stored as run.json `interleave {name, order_seed, order_sha256, positions [{cell, position}]}`), so the plan hash and the factory.mixed comparison cover it, in src/ai/factory/factory_run.cpp
- [X] T006 [US1] planInterleave: read every arm and pool, build the canonical pairs, the order and DIR/order.json (`{schema, order_seed, plan_sha256, runs [{name, label, pool_sha256}], positions, order_sha256}`), refusing factory.order_changed when an existing order.json differs, and plan every run with its pin, in src/ai/factory/factory_interleave.cpp
- [X] T007 [P] [US1] Test: same seed gives byte-identical order.json in two fresh folders, another seed a different order, plan refusals (1 run, 17 runs, duplicate name or folder, unknown field) in tests/core_standalone/factory_interleave_check.cpp

## Phase 4: User Story 2 - Send in order (P1)

- [X] T008 [US2] runFactory: with onlyCell, the work list is that cell only when it has no attempt (jobs 1); the attempt record gets `order {seed, position, order_sha256}` when run.json has an interleave pin (first attempt and rerun), in src/ai/factory/factory_run.cpp
- [X] T009 [US2] writeRunEnvelope adds parameters order_seed and order_sha256 for an interleaved run, in src/ai/factory/factory_run.cpp
- [X] T010 [US2] runInterleave: positions in order, skip cells with an attempt, call runFactory(onlyCell) per open position, append DIR/progress.tsv (position, run, cell, state, code) after the record, count sends against the cap across runs, halt on paused/stopped/refusal, keep going on exit 3 and return the combined result, in src/ai/factory/factory_interleave.cpp
- [X] T011 [US2] `factory interleave --plan FILE --out DIR [--dry-run] [--cap-cells N] [--unattended]` (refuses --pilot with factory.interleave; dry run prints the order sha256 and per run `run <name> label <label> plan sha256 <hex> cells <n>`) in src/cli/factory_batch_cli.cpp and its usage text; add "interleave" to isFactoryBatchCommand
- [X] T012 [P] [US2] Test: a two-run planted interleave sends in position order, every record carries its position, both envelopes name the order hash and pass the envelope check, a missing consent halts at its position, in tests/core_standalone/factory_interleave_check.cpp

## Phase 5: User Story 3 - Resume (P1)

- [X] T013 [US3] Test: cap 2 then resume sends every position once in order (no duplicates), a changed seed in the same output folder is refused with factory.order_changed and 0 sends, in tests/core_standalone/factory_interleave_check.cpp

## Phase 6: Polish

- [X] T014 [P] Document `factory interleave` (plan schema, order, stamps, resume, exit codes) in docs/cli/README.md
- [X] T015 Build Release and run `core.factory_interleave`, `core.factory_run`, `cli.envelope` and the factory CLI tests (quickstart.md)

## Dependencies

T001-T004 first. US1 (T005-T007) before US2 (T008-T012). US3 (T013) needs T010. T014 can run any time.

## Parallel Example

T007 and T014 are on different files from T005-T006.

## Implementation Strategy

MVP is US1 plus US2 (the ledger acceptance). US3's resume comes from the skip rule in T010; T013 proves it.

## Verification (speckit-implement, 2026-12-17, slot-3)

- Release build passed. Targeted tests passed:
  - `core.factory_interleave` (after the test fixes);
  - the other 40 tests in the `(core|cli).factory_*`, `cli.envelope`, `core.arm_envelope`, `regress.*` and
    `governance.r6_test_honesty` run.
- CLI smoke test with two mock arms (dev only, scratch folder): `--dry-run` printed the order and plan hashes and sent
  nothing, `--pilot` was refused with `factory.interleave`, and the run sent B1 A1 B2 A2 as positions 1..4 with exit 0.
