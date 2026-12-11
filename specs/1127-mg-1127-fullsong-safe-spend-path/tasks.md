---
description: "Task list for MG-1127 FS-A fullsong safe spend path"
---

# Tasks: FS-A fullsong safe spend path (MG-1127)

**Input**: Design documents from `specs/1127-mg-1127-fullsong-safe-spend-path/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/fullsong-cli.md, quickstart.md
**Tests**: requested (constitution V, spec FR-010, SC-001..SC-005); written first; the defaults-identity golden is
captured before any change to `rv`.

Abbreviations: `rv` = tests/tools/real_validation.cpp, `t` = tests/qt/fs/fsa_route.cpp (new, one QTest program; each
ctest runs one slot), `cm` = tests/qt/CMakeLists.txt, `fx` = tests/fixtures/mg1127/.

## Phase 1: Setup

- [X] T001 Add the test program `fsa_route` in `cm` (pattern of `tests/qt/gen/`: `mg_test_program(mg_qt_tests fsa_route qt/fs/fsa_route.cpp)`, links `mg_real_validation mg_core Qt6::Test Qt6::Core`, `MG_FIXTURE_DIR`) and five ctests `fullsong.fsa_mock_route`, `fullsong.fsa_dry_run_w`, `fullsong.fsa_song_cap`, `fullsong.fsa_strict_options`, `fullsong.fsa_resume_identity`, each `COMMAND mg_qt_tests fsa_route <slot>`, `RUN_SERIAL TRUE TIMEOUT 300`, offscreen environment; skeleton `t` with the five slots and helpers (temporary folder, `run()`, `spyZero()`, `readJson()`)
- [X] T002 Write slot `resumeIdentity` part (b) in `t`: mock local fullsong runs (`--mock yes`, script `ok`, `--windows first-window-per-track`, `--repairs 1`, `--critique 0`) for `plan_only` and `tool_use` with `mgrv::testing::recordRequests(true)`; compute sha256 over the recorded request strings joined with `\n` and read `report.final.hash` from `result.json`; run each variant twice and require equal values (the golden must be deterministic); when env `MG1127_WRITE_GOLDEN=1` write them to `fx/defaults-identity.json`, else compare
- [X] T003 Build, run `fullsong.fsa_resume_identity` with `MG1127_WRITE_GOLDEN=1` on the unchanged `rv` to capture `fx/defaults-identity.json`; add `fx/README.md` (what, how captured, source commit); commit before any `rv` change

## Phase 2: Foundational (strict option parse; blocks every story)

- [X] T004 In `rv` add `struct FullsongOptions` and `std::optional<FullsongOptions> fullsongOptions(const Args&)` per data-model.md: "repairs 0..4", "critique 0..3", "workers 1..16", "max tokens 1..128000", "timeout 1..3600", yes/no flags through `strictYesNo`, `--windows` "all / first-window-per-track / keys:K1,K2,... (known keys, at least one)", `--variant` with a usage line, the mock-script names of the contract, and `--song-cap-usd` "USD > 0, at most 6 fraction digits"; defaults equal today's (`repairs 2`, `critique 1`, `workers 1`, max tokens 8192 local / 3000 claude, timeout 900 local / 300 claude)
- [X] T005 Use the parsed values everywhere in `cmdFullSong` (dry run and run) instead of `a.num(...)` / `a.get(...) == "yes"`; keep the GEN option parse (`genSettingsFrom`) as is; run T003's golden check (must still pass)

**Checkpoint**: defaults-identity still passes; all values come from one strict parse.

## Phase 3: User Story 1 - mock route (P1) MVP

- [X] T006 [US1] Write slot `mockRoute` in `t`: 2-window `keys:` runs (`plan_only` and `tool_use`) with `window_ok`, `window_repair`, `window_tools` (T), `window_loop` (T); assert window outcomes, adapter send counts (P ok: 2; P repair: 4; T tools: 4 with 2 tool calls; T loop: iteration bound x (repairs+1) per window at most), spy 0 transport attempts / host lookups / network objects; `--provider claude --mock yes` without `--key-ring-ledger` exits 2 with 0 chain builds
- [X] T007 [US1] In `rv` extend `MockAdapterState`/`MockAdapter` with the scripts `window_ok`, `window_repair`, `window_tools`, `window_loop`, `window_uncertain`: find the window by the first user turn's `task` key in `orch::studyWindows(offlineReference())`, answer `orch::roleResultDocument("scripted mock window", {}, orch::windowPatch(reference, w))`; repair = first-attempt request (no `repair` field) gets non-JSON text; tools = no tool result yet and tools offered → one call of the first offered tool with `{}`; loop = always a call; uncertain = the run's second adapter request returns `FailureKind::Timeout` `transport.timeout` (not before sending)
- [X] T008 [US1] In `rv` require `--key-ring-ledger` for a Claude mock fullsong run that is not a dry run (exit 2 before any chain); pass `""` to `cb.init` (the key file is never read on fullsong)

## Phase 4: User Story 2 - dry run W (P1)

- [X] T009 [US2] Write slot `dryRunW` in `t`: claude mock dry runs on a 2-window `keys:` selection for P and T with a temporary spend file; for each cell recompute `first_input_tokens` from `windowSystemText` + `orch::windowRequestText(w)` (+ tool definitions in T) via `ai::estimateInputTokensUpperBound` + 400 and the worst case via the growth rule; assert T >= P per cell, W grows with `--repairs`; `--dry-run maybe` exits 2; spy 0; spend file bytes unchanged
- [X] T010 [US2] In `rv` build the first request per provider window in the dry run (system text + suffix, user turn, max tokens, T tool definitions: `orch::critiqueClientTools` on the skeleton snapshot, plus `windowTools` when `--rich-tools yes`, or the GEN arm set on the GEN route) and price it; requests per cell = (repairs+1) x (critique+1) x (1 or the iteration bound: `ai::ToolLoopOptions{}.maxIterations` or the GEN turn bound); record `iteration_bound`, `song_cap_usd`
- [X] T011 [US2] In `rv` add the credit-gate row to the fullsong dry run on ring runs (`caps.credit_gate` {`gate_usd`, `used_usd`, `room_usd`}; reason `budget.credit_gate` when used + W > 800)

## Phase 5: User Story 3 - song cap and credit gate (P1)

- [X] T012 [US3] Write slot `songCap` in `t` on a mock key ring (temporary `--key-ring-ledger`, `--share research`, `--mock yes`): (a) song cap just above one request's worst case → exactly 1 adapter send, then `real.song_cap`, exit 3, `result.json` `stop_reason` `song_cap`, a `refused` wire line, ledger no open reservation; (b) missing `--song-cap-usd` → exit 2, 0 chain builds; (c) song cap above the share room → exit 3 `budget.song_cap_over_room`, 0 chain builds; (d) planted ledger with spent near 800 → first request refused `budget.credit_gate`, 0 adapter sends; (e) `--song-cap-usd` with `--provider local` → exit 2
- [X] T013 [US3] In `rv` `WireState`: `std::optional<std::int64_t> songCapMicros`, `std::int64_t chargedMicrosThisRun`, `bool creditGate`; in `WireGuard::send` add the song-cap check after the share-cap check and the credit-gate check after the ring combined check (FR-004 order), each halting with halt reason `song_cap` / `credit_gate`, appending a `refused` wire line and returning `real.song_cap` / `budget.credit_gate`; add charged micros after each result
- [X] T014 [US3] In `rv` `cmdFullSong`: start checks before the workspace (song cap required on a Claude ring non-dry run, exit 2; with local provider or offline variant exit 2; over the share room exit 3 `budget.song_cap_over_room`); set `songCapMicros` and `creditGate` on the wire; `result.json` fields `mock`, `song_cap_usd`, `charged_usd`, `credit_gate_usd`, `stop_reason`

## Phase 6: User Story 4 - strict options (P2)

- [X] T015 [US4] Write slot `strictOptions` in `t`: the bad-value table of spec US4 AS1 (each exit 2, spy 0, ledger/spend file absent or unchanged), `--rich-tools yes --variant plan_only` exit 2, `--key-file x` exit 2 (file never created/opened: planted path absent), and the accepted recorded values (dry runs, exit 0)
- [X] T016 [US4] Remove `key-file` from the fullsong row of `commandRow` in `rv`; update `test_real_validation_authz` only if its option-coverage check needs the row change

## Phase 7: User Story 5 - resume and identity (P2)

- [X] T017 [US5] Write slot `resumeIdentity` part (a) in `t`: per variant, a 2-window mock run with `--checkpoint F --mock-script window_uncertain` (exit 3, halted), then the same command with `--mock-script window_ok`: the first answer replayed (adapter sends for it 0), `uncertain_not_resent` 1, the uncertain window fails `real.uncertain`, no adapter send for it
- [X] T018 [US5] Fix anything T017 shows in `rv` (expected: none; `ReplayProvider` unchanged)

## Phase 8: Polish

- [ ] T019 Run the targeted tests (`fullsong.fsa_`, `test_real_validation`, `^gen\.`, `^(governance|docs)\.`, `^cli\.`) through the test pool; record results in quickstart.md
- [X] T020 [P] Update the `rv` header comment for fullsong (options, scripts, refusals) and contracts/fullsong-cli.md if anything moved

## Dependencies

T001-T003 first (golden before code). T004-T005 block all stories. US1 (T006-T008) before US3/US5 (their tests use the
window scripts). US2 independent of US1 (dry runs need no adapter). US4 after T004. Polish last.

## Parallel Opportunities

Test slots T006, T009, T012, T015, T017 are in one file and are written sequentially; `rv` edits are sequential (one
file). T020 can run beside T019.

## Implementation Strategy

MVP = Phases 1-3 (golden, strict parse, mock route). Then US2, US3 (the money checks), US4, US5. Commit after every
phase.
