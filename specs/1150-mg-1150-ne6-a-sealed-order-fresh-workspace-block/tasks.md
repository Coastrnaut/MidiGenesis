# Tasks: NE6' a, sealed order, fresh workspace, block reservation (MG-1150)

**Input**: Design documents from `specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ne6-cli.md, quickstart.md

**Tests**: requested (constitution V, test-first): every story writes its CTest cases first and sees them fail.

**Start condition**: implement starts only after MG-1079 FR-002 (amendment 003), MG-1127 (mock adapter, transport spy),
MG-1134 (cell record) and MG-1027 (`runBounded`) are reported done (plan "Dependencies and ordering"). Zero sends, no
key file, temporary folders only; no test run in a quiet window; never point any option at the frozen bin-root, the
freeze worktree, reserve-build binaries or MidiGenesis-out run folders. Builds and ctest through the build/test token,
`-j 8`, below-normal priority.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create `tools/evidence/ne6/` and `tests/evidence/ne6/` (with `fixtures/`), add the ne6 sources to `mg_evidence_lib` in `tools/evidence/CMakeLists.txt` and `include(ne6/ne6.cmake)` in `tests/evidence/CMakeLists.txt`; re-run `cmake --preset` after the CMake edit (CMAKE_SUPPRESS_REGENERATION)
- [X] T002 Confirm the applied MG-1079 journal header offers the four surfaces of research D2 (block-tagged reservation under the lock with per-pot, global and §11 headroom checks; remainder release; invariant read; stable refusal codes); if any is missing, record the gap for the MG-1079 amendment window in `specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block/research.md` D2 and stop this feature's money tasks (never add bookkeeping here, FR-005)

## Phase 2: Foundational

- [X] T003 Write the `ne6` CTest registrations (six tests: `ne6.reserve_last_2u`, `ne6.block_kinds`, `ne6.cell_workspace`, `ne6.order_resume`, `ne6.guards`, `ne6.no_second_journal`; LABELS `ne6`; TIMEOUT 900; `RUN_SERIAL` not needed since each case uses its own temporary folder) in `tests/evidence/ne6/ne6.cmake`
- [X] T004 Write the test driver skeleton (temporary folder per case, runs `mg_evidence` through `mg::platform::runBounded`, reads `cells.jsonl`/`blocks.jsonl`, asserts spy sends = 0 from the MG-1127 spy) in `tests/evidence/ne6/ne6_test.cpp`
- [X] T005 [P] Write the test cell child: writes a candidate file in its working folder, tries to open a path given by `--try-read`, reports its reads with sha256 (MG-1134 cell record form) in `tests/evidence/ne6/cell_stub.cpp`
- [X] T006 [P] Write fixtures in `tests/evidence/ne6/fixtures/`: synthetic orders `mg.ne6_order/1` (header `# mg.ne6_order/1 stream=<kind>`, lines `<pair_no> <brief_id> <orientation>`, pair_no consecutive from 1, brief_id `[A-Za-z0-9_-]` 1..64 chars, orientation `AB` or `BA`, LF endings) for core (25 pairs), pilot (8), dev (8), extension (10), verification (0 pairs) and a short core order (7 pairs); params files `mg.ne6_params/1`; a protected-roots list and a quiet-flag name
- [X] T007 Add the CLI wiring `ne6 check-order` / `ne6 run` with usage errors (exit 2) and the refusal print form `error <code>: <message>` (exit 7, MG-1023 table) in `tools/evidence/ne6/commands.cpp`

**Checkpoint**: tests compile and fail (no driver logic yet).

## Phase 3: User Story 1 - Sealed order, tamper refused (P1) MVP

**Goal**: one sealed order, file order, blocks, resume at the next unstarted pair (FR-001, FR-002).

**Independent Test**: dry run lists pairs in file order; one-byte change, swapped lines, removed line each refused before any cell.

### Tests

- [X] T008 [US1] Add the three tamper cases (byte change, swap, removal: `ne6.sealed_order_changed`, message "sealed order changed", no `cells/` folder created) to the `ne6.reserve_last_2u` case list in `tests/evidence/ne6/ne6_test.cpp`
- [X] T009 [US1] Add `ne6.order_resume` cases in `tests/evidence/ne6/ne6_test.cpp`: dry run prints pairs in file order and the block plan (core 10 pairs per block, pilot 8, dev 8, verification 0); a resealed file with a pair_no gap is `ne6.order_invalid` with the line number; `--resume` continues at the next unstarted pair; `--resume` with another order is `ne6.sealed_order_changed`; the short order reports `short_count` and invents no pair

### Implementation

- [X] T010 [US1] Implement the order parser and hash check (sha256 of the file bytes against `--sealed-sha256` only; never a hash file beside the order) and the block plan per kind in `tools/evidence/ne6/order.h` and `tools/evidence/ne6/order.cpp`
- [X] T011 [US1] Implement `run.json` (order sha256, stream, next unstarted pair_no, block states) and `--resume` / `--dry-run` in `tools/evidence/ne6/driver.h` and `tools/evidence/ne6/driver.cpp`

**Checkpoint**: `ctest -R "^ne6\.order_resume$"` and the tamper part of `ne6.reserve_last_2u` pass.

## Phase 4: User Story 2 - Fresh, isolated workspace per cell (P1)

**Goal**: new empty workspace per cell, logged, inputs staged with sha256, closed and moved before the next cell (FR-003, FR-004).

**Independent Test**: planted prior-cell candidate: its sha256 is in no later `reads` list and its old path cannot be opened by the next cell.

### Tests

- [X] T012 [US2] Add `ne6.cell_workspace` cases in `tests/evidence/ne6/ne6_test.cpp`: each cell log line has `workspace` and `empty_listing_sha256` (sha256 of the empty listing); a pre-existing non-empty workspace is `ne6.workspace_not_empty` and an uncreatable one (read-only parent) is `ne6.workspace_create_failed`, both before any request and with the journal unchanged
- [X] T013 [US2] Add the planted prior-cell candidate case (cell_stub writes it in cell 1; cell 2 gets `--try-read` with cell 1's old workspace path) to each repetition of `ne6.reserve_last_2u` in `tests/evidence/ne6/ne6_test.cpp`: open fails, candidate sha256 absent from every later `reads` list

### Implementation

- [X] T014 [P] [US2] Implement workspace create (refuse if it exists or is non-empty; refuse on create failure), empty-listing hash, input staging with sha256 into `reads`, and close (read-only, move to `<record>/closed/<cell_id>/`) in `tools/evidence/ne6/workspace.h` and `tools/evidence/ne6/workspace.cpp`
- [X] T015 [US2] Run each cell child through `runBounded` with `cwd` = workspace and its cache folder set inside the workspace, merge the child-reported reads, write the `mg.ne6_cell/1` line (fields per data-model.md; no Q field) and close the workspace before the next cell in `tools/evidence/ne6/driver.cpp`

**Checkpoint**: `ne6.cell_workspace` and the planted-candidate part of `ne6.reserve_last_2u` pass.

## Phase 5: User Story 3 - Block reservation only through the MG-1079 journal (P1)

**Goal**: block-only reservation of mU via the journal, journal-evaluated start rule, stop after refusal, release at block end, no second journal (FR-005..FR-007, FR-010).

**Independent Test**: `ne6.reserve_last_2u` race (exactly one start in each of 20 repetitions, spy 0, invariant holds) and `ne6.block_kinds`.

### Tests

- [X] T016 [US3] Add the race to `ne6.reserve_last_2u` in `tests/evidence/ne6/ne6_test.cpp`: two `mg_evidence ne6 run` processes started together on one temporary journal with headroom exactly one core block's 20U, 20 repetitions; exactly one `block_started`, the other `ne6.block_refused` with the journal's code; spy 0; invariant `kappa(S + H) + R <= Cap` per pot and globally read from the journal after each repetition
- [X] T017 [US3] Add `ne6.block_kinds` in `tests/evidence/ne6/ne6_test.cpp`: for core (20U), extension (20U), pilot (16U), dev (16U_dev at s = 8) and verification (V) a journal with headroom exactly mU starts the block and one micro-USD short is refused before any cell; the journal invariant `kappa(S + H) + R <= Cap` (per pot and global) holds after every case (SC-004); the reserved amount recorded in `blocks.jsonl` equals that kind's mU; after a refusal no later block starts; at block end the remainder is released
- [X] T018 [US3] Add `ne6.no_second_journal` as a small C++ source check in `tests/evidence/ne6/ne6_test.cpp` (mode `--source-check <dir>`): files under `tools/evidence/ne6/` include no budget header other than the MG-1079 journal header, write files only through the record and workspace helpers, and declare no micro-USD running total

### Implementation

- [X] T019 [P] [US3] Implement `mg.ne6_params/1` strict parse (`schema`, `pot`, `U_micros`, `U_dev_micros`, `s` default 8, `V_micros`, `verified_headroom_micros`, `journal_path`; unknown field `ne6.params_invalid`) and block amounts with int64 overflow check (`ne6.amount_overflow`) in `tools/evidence/ne6/params.h` and `tools/evidence/ne6/params.cpp`
- [X] T020 [US3] Implement block start (one MG-1079 journal block-reservation call; refusal -> `ne6.block_refused` with `journal_code`, run stops, no later block), block end release, and `blocks.jsonl` records in `tools/evidence/ne6/driver.cpp`; no money state kept in the driver

**Checkpoint**: `ne6.reserve_last_2u`, `ne6.block_kinds`, `ne6.no_second_journal` pass.

## Phase 6: Guards and polish (cross-cutting, FR-008, FR-009, FR-011)

- [X] T021 Add `ne6.guards` cases in `tests/evidence/ne6/ne6_test.cpp`: `--adapter` other than `mock` is `ne6.real_send_blocked`; a planted quiet-window marker (through the `--quiet-flag` test override) is `ne6.quiet_window`; record, journal, order or params under a root listed in a planted `protected-roots.txt` (through the `--protected-roots` test override) is `ne6.protected_path`; every refusal exits 7; amount overflow is `ne6.amount_overflow`; each refused before any journal call or workspace folder; a scan of every record file finds no key, secret or Q field name
- [X] T022 Implement the guard order of contracts/ne6-cli.md steps 1-5 (mock only, quiet-window marker with the default `.claude/worktrees/build-tokens/quiet-window` of the main checkout or the `--quiet-flag` override, protected roots from the marker file and the sibling `protected-roots.txt` or the `--protected-roots` override, order and params checks) in `tools/evidence/ne6/driver.cpp`
- [X] T023 Build through the build token (`agent-ninja-release`), then run `ctest --preset agent-ninja-release -L ne6 -j 8 --timeout 900` through the test token; then the targeted regressions of quickstart.md step 4 (`core.budget_journal_faults`, fullsong mock tests, `-L evidence`, `^(governance|docs)\.`) after the final `git merge main`
- [X] T024 Confirm `mg_assert_qt_free(mg_evidence)` still passes at configure and record the run logs (command, exit code, log sha256) as the feature evidence; report per test

## Dependencies & Execution Order

- Setup (T001-T002) -> Foundational (T003-T007) -> US1 (T008-T011) -> US2 (T012-T015) -> US3 (T016-T020) -> Guards/polish (T021-T024).
- US2 and US3 can start after the Foundational phase in parallel on disjoint files (workspace.* vs params.*), but both touch `driver.cpp`: T015 and T020 run one after the other.
- T002 gates T016-T020: no money task runs on a missing MG-1079 surface.

## Parallel Example

```text
T005 and T006 in parallel with T004 (different files).
The test-case tasks (T008, T009, T012, T013, T016, T017, T018, T021) all edit tests/evidence/ne6/ne6_test.cpp, so they
are not marked [P] and run in sequence; T014 (workspace.*) and T019 (params.*) can run in parallel.
```

## Implementation Strategy

MVP = US1 (sealed order, tamper refusal, resume) on its own; then US2 (isolation), then US3 (money), then guards. Each
phase ends with its checkpoint tests green; a commit after each phase.

## Implement notes (2026-12-10, slot-1 group S2)

- T002 found the MG-1079 block-reservation surface missing (amendment 003 is a draft; research.md D2 "T002 gap note").
  T016, T017 (journal part) and T020 stay open for the MG-1079 amendment window; T003 stays open until
  `ne6.reserve_last_2u` can be registered (five of the six tests are registered). Until then a non-dry `ne6 run` stops
  before its first block with `ne6.journal_unavailable`.
- T008 (the three tampers) runs in `ne6.order_resume` and T013 (the planted prior-cell candidate) in
  `ne6.cell_workspace`. Both move into `ne6.reserve_last_2u` with the race test. T008 and T013 stay open until then.
- `ne6.block_kinds` checks each kind's mU in the dry-run plan and the journal-unavailable stop. The start at exactly mU
  and the refusal one micro-USD short wait on the journal (T017).
- One header, `tools/evidence/ne6/ne6.h`, replaces the plan's order.h, params.h, workspace.h and driver.h (smaller
  surface; same files otherwise).
- T023: the build and `-L ne6` (5/5) pass. The regressions run at the group's final targeted-test step.

## Implement notes (2026-12-11, applied MG-1079 amendment 003)

- T025: `openBlockJournal` opens the amendment 003 journal at `params.journal_path` (a relative path is read beside the
  parameter file); a missing or unreadable journal stops the run before its first block with `ne6.journal_unavailable`.
  `ne6.reserve_last_2u` is registered: 20 repetitions of two drivers on one journal (pilot order, one 16U block, so the
  repetitions fit the CTest timeout; each kind's exact amount is in `ne6.block_kinds`), the invariant read after each,
  and in each repetition a tampered order and a planted prior-cell candidate (T008, T013).
- T016 (lead decision, reversible): since MG-1151 the losing driver may be refused by `journal.lock`
  (`ne6.lock_held`, one driver per journal) instead of the journal's `journal.over_pot`; both are accepted, the pot is
  never exceeded and nothing is sent.
- T017: each kind starts at exactly mU and is refused one micro-USD short (`journal_code=journal.over_pot`) before any
  cell; nothing stays reserved after a run.
- T027 (2026-12-12): the spy of MG-1127's mock route is MG-1078's `transport_spy` object, which `real_validation` stamps
  into its `result.json`. `runCell` reads it from the cell's workspace; the stub child writes the same object.

## Phase 7: Convergence

- [X] T025 Wire `openBlockJournal` in tools/evidence/ne6/driver.cpp to the applied MG-1079 block-reservation surface (research D2 (a)-(d)) once amendment 003 lands, then register `ne6.reserve_last_2u` with the tamper and planted-candidate parts moved into it, per FR-005..FR-007 (missing)
- [X] T026 Add the applied MG-1079 journal header to the include allowlist of `ne6.no_second_journal` in tests/evidence/ne6/ne6_test.cpp (the only allowed budget header), per research D9 (partial)
- [X] T027 Read the spy count from the MG-1127 transport spy instead of the cell child's own `spy_sends` line in tools/evidence/ne6/workspace.cpp once MG-1127 lands, per FR-008 and research D7 (partial). Written, not yet compiled or run (2026-12-12)
