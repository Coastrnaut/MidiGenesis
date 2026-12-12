# Tasks: GEN adapter c, G5 replay, G6 complete mock F16, G7 receipts

**Input**: specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/ (spec, plan, research, data-model, contracts/, quickstart)
**Tests**: requested (FR-003, FR-011, SC-001..SC-005); mock adapter, transport spy and temp folders only. Tests are
written first and must fail without the feature (constitution V).
**Prerequisite**: MG-1145, MG-1146, MG-1134, MG-1133 and MG-1101 merged on the feature branch. Before they land,
implement may pre-build against stubs with a divergence note (research.md R7); pass waits for them.
**Guards for every task**: never during a quiet window (E06/E13/E29/E41/E46/E49); never read or write the frozen
bin-root, the freeze worktree, the reserve-build binaries or MidiGenesis-out run folders; no key file, no provider,
spy 0; prune out/r6-holdout from any search.

## Phase 1: Setup

- [X] T001 Record the SC-005 baseline: run the existing fullsong, `core.final_turn`, `core.role_tool_use` and `cli.studio.toolsafety*` tests on the branch before changes (through the test token) and note the pass list in specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/quickstart.md
- [X] T002 [P] Create the two disjoint fixture sets tests/fixtures/mg1147/set-a/ and tests/fixtures/mg1147/set-b/: 16 F16 window snapshots each (MG-1146 validated-snapshot format), the scripted call arguments and seeds; no snapshot revision hash shared between the sets (FR-003); add tests/fixtures/mg1147/README.md stating provenance (synthetic, hand-made, no copied music)

## Phase 2: Foundational

- [X] T003 Declare the receipt row, replay record, snapshot store and F16 verdict types (fields exactly as data-model.md: receipt `outcome` is `delivered` or `refused`; refused rows have no `output_sha256`; delivered rows have no `refusal_code`; `verdict` is `complete` or `incomplete`, no partial state) in include/midigenesis/orchestration/gen_receipts.h and include/midigenesis/orchestration/gen_replay.h (Qt-free)
- [X] T004 Add the snapshot store: write each MG-1146 validated snapshot once to `<run>/gen-snapshots/<snapshot_sha256>.json` (content-addressed input, not an output cache) and read it back with a sha256 check, in src/orchestration/gen_replay.cpp (FR-012)
- [X] T005 Add the test-only dispatch hook `beforeHandler` (unset by default, no effect when unset) to the GEN dispatch seam of MG-1145/MG-1146, and confirm GEN dispatch keeps no memo table of any scope (FR-002), in src/orchestration/full_song_workflow.cpp (GEN route only)

## Phase 3: User Story 1 - Replay byte for byte, no cache between cells (P1)

**Goal**: FR-001..FR-004, FR-012. **Independent test**: `gen.replay_no_cache`.

- [X] T006 [US1] Tests first in tests/core_standalone/gen_replay_check.cpp, registered as `gen.replay_no_cache` in tests/core/CMakeLists.txt (mg_core_tests, mock adapter, spy): (a) replay every receipt of a mock run on set A and on set B -> 100% byte-equal; (b) sets A and B share no snapshot hash; (c) planted `beforeHandler` returning set A's output for set B's call -> replay reports `gen.replay_mismatch` naming the order number and the test asserts that failure; (d) deleted or altered snapshot file -> `gen.replay_snapshot_missing`; (e) planted handler digest change -> `gen.replay_digest_mismatch`; (f) refused receipt replays by repeating its code; (g) MG-1145 census built twice on one build and planted tool set -> byte-equal documents (FR-004, SC-004); (h) the same call made twice inside one attempt runs the handler twice (handler
  call counter == 2, FR-002 within-cell); (i) the replay entry function that `gen-replay` calls (the guard runs inside it, so the core
  test covers the CLI path), with a planted quiet-window marker file (MG-1145 convention), and with the run or output folder under a planted
  bin-root path, refuses (exit 7) before reading any receipt (FR-010); spy 0 in all cases
- [X] T007 [US1] Implement replay of one receipt and of a whole run (load snapshot by hash, recompute handler digest, call the handler with the logged arguments and seed, compare output sha256; codes `gen.replay_mismatch`, `gen.replay_digest_mismatch`, `gen.replay_snapshot_missing` with the order number) in src/orchestration/gen_replay.cpp (FR-001, FR-012)
- [X] T008 [US1] Add the `real_validation gen-replay --run <dir> [--out <replay.json>]` subcommand per contracts/gen-replay-cli.md (no provider, no key file, MG-1145 quiet-window and bin-root guard before any work, exit 0 pass / 5 mismatch / 7 guard or unreadable log / 2 usage) in tests/tools/real_validation.cpp (FR-010)

## Phase 4: User Story 2 - Mock F16 complete only at 16/16 (P1)

**Goal**: FR-005, FR-006, FR-007, FR-011. **Independent test**: `gen.mock_f16_complete`.

- [X] T009 [US2] Tests first in tests/core_standalone/gen_mock_f16_check.cpp, registered as `gen.mock_f16_complete` in tests/core/CMakeLists.txt: (a) `gen_f16` script on the F16 T arm -> verdict `complete`, windows_planned 16, windows_model_written 16, windows_accepted 16, max_calls_per_attempt <= 3, sends_real 0, no key file opened; (b) `gen_f16_fail_window` with window K -> verdict `incomplete`, `failed_windows` == [K], the test treats it as a fail; (c) a window answered by the MG-1101 final turn counts as model-written; (d) planted tool definitions pushing the worst-case request over the ceiling -> `gen.input_ceiling`; (e) a run without the GEN route writes no `gen_f16` key and no receipts (byte-identical records); (f) the mock F16
  run entry function that `fullsong` calls (guard inside it), with a planted quiet-window marker file (MG-1145 convention), and with the
  output folder under a planted bin-root path, refuses (exit 7) before any window starts (FR-010)
- [X] T010 [US2] Implement the scripted GEN mock replies (`gen_f16`: per window one tool_use of an offered read-only tool, then a valid patch whose content depends on the tool output; `gen_f16_fail_window`: window K invalid on the initial attempt and both repairs) in src/orchestration/gen_f16_mock.cpp and include/midigenesis/orchestration/gen_f16_mock.h (FR-005)
- [X] T011 [US2] Compute the F16 verdict (counts, failed windows in window order, max calls per attempt, worst-case serialized request with all tool definitions vs MG-1127's request-byte bound as applied by MG-1145, spy count) and write it as `gen_f16` in `result.json` on the GEN route only, in src/orchestration/gen_f16_mock.cpp and src/orchestration/full_song_workflow.cpp (FR-006, FR-007)
- [X] T012 [US2] Accept `--mock-script gen_f16 | gen_f16_fail_window` and `--mock-fail-window K` on `real_validation fullsong` only with `--mock yes` and the GEN route (else exit 2), call the MG-1145 guard first, exit 0 complete / 5 incomplete / 7 guard per contracts/mock-f16-verdict.md, in tests/tools/real_validation.cpp (FR-006, FR-010, FR-011)

## Phase 5: User Story 3 - A receipt for every tool call (P1)

**Goal**: FR-008, FR-009, FR-013. **Independent test**: receipt cases of `gen.mock_f16_complete`.

- [X] T013 [US3] Tests in tests/core_standalone/gen_mock_f16_check.cpp: (a) receipts == tool calls per window in count and order against `result.json` `windows[i].tool_calls`; (b) every row has the data-model.md fields; (c) a planted G2/G4 refusal writes a row with `refusal_code` and no `output_sha256` and counts as a tool call; (d) a planted dropped receipt -> `gen.receipt_count` naming the window; (e) an output over MG-1134's retention limit keeps hash and size, and replay still passes; (f) a scan of all rows finds no key, credential, header or transcript text (FR-013)
- [X] T014 [US3] Build one receipt row per GEN call (delivered or refused) and append it through MG-1134's tool-result log writer, never a second log, in src/orchestration/gen_receipts.cpp; hook it into the GEN dispatch in src/orchestration/full_song_workflow.cpp (FR-008, FR-013)
- [X] T015 [US3] Check receipt count per window against `result.json` at the end of each window and fail the run with `gen.receipt_count` naming the window on a mismatch, in src/orchestration/gen_receipts.cpp (FR-009)

## Phase 6: Polish and cross-cutting

- [X] T016 Run, through the build and test tokens at below-normal priority with `-j 8` and `--timeout 900`: the Release build, `^gen\.(replay_no_cache|mock_f16_complete)$`, the T001 baseline list (SC-005, must still pass unchanged), `^(governance|docs)\.`, and the CLI/fullsong suites touched; record results in specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete/quickstart.md
- [X] T017 Confirm the Qt-free rule: the new orchestration sources include no Qt header (configure-time mg_core link check and `governance.qt_free_core` pass)
- [X] T018 Run /speckit-converge and append any unbuilt work to this file

## Dependencies

- Setup (T001, T002) -> Foundational (T003-T005) -> US1 (T006-T008), US2 (T009-T012), US3 (T013-T015) -> Polish.
- US3 receipts feed US1 replay at run level: T007's whole-run replay reads T014's rows; unit cases of T006 can use
  hand-written receipts, so US1 and US2 can start in parallel; T006(a) needs T014 for the end-to-end case.
- Tests (T006, T009, T013) are written before their implementation tasks and must fail first.

## Parallel opportunities

- T002 [P] alongside T001.
- After Phase 2: T006/T007 (gen_replay.*) and T009/T010 (gen_f16_mock.*) touch different files and can proceed side by
  side; T011, T012, T014 share full_song_workflow.cpp or real_validation.cpp and run in sequence.

## Implementation strategy

MVP = US1 (replay with no cache) on hand-written receipts, then US2 (mock F16 verdict), then US3 (receipts) which
closes the end-to-end replay case. One commit per task group; the feature is recorded only from a batch gate.

## Phase 7: Convergence

- [X] T019 Write one receipt row per GEN tool call (delivered or refused) on the real GEN route of `fullsong --tool-subset gen-t` into the run's tool-result log, store each window's validated snapshot in `gen-snapshots/`, and fail the run with `gen.receipt_count` naming the window when the receipt count differs from the window's tool-call count, in tests/tools/real_validation.cpp per FR-008, FR-009 (partial)
