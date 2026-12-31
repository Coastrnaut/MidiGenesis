# Tasks: What the operator sees of spend (MG-1338)

**Targeted tests (cycle-time rule 2)**:
`^(backlog\.cap_0052\.ac0[1-5]_.*|backlog\.rr19_0014\..*|core\.studio_budget_refused_proposals|cli\.r6_studio_provider.*|test_real_validation_authz|governance\.(interface_index|r6_test_honesty))$`
(part 1 runs `ac0[1345]`; the AC-2 split runs `ac02` with the same regression rows)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/spend-views.md](contracts/spend-views.md), [quickstart.md](quickstart.md)

**Agent scope**: planted song stores, spend files, journals, key-ring ledgers and run folders; mock providers; zero
outbound connections; no paid run, no `claude`, no live model call. Reading the views on real data is operator work.

**Split marker**: tasks marked **[split]** belong to the proposed AC-2 split id (per-song cost view, after MG-1376);
all others are MG-1338 part 1. AC-4 tasks start only once MG-1336's `journalRequestDetails` is on main.

**Test names (from the ledger)**: `backlog.cap_0052.ac01_show_cost_accepted_output`,
`backlog.cap_0052.ac02_show_cost_valid_output`, `backlog.cap_0052.ac03_show_duplicate_role_budget_configura`,
`backlog.cap_0052.ac04_show_share_ring_reservation_separate`, `backlog.cap_0052.ac05_show_cost_accepted_output`.
**Interface changes**: `studio budget show` gains `diagnostics`; `real_validation spend-total` gains held lists and
ring attribution fields; split: new `factory song-cost` (`mg.factory.song_cost/1`).

**2026-12-31**: T002 and T003 had their two checks the wrong way round and are corrected below (spec.md, session 2026-12-31).
T010 and T011: the test runs in `mg_qt_tests`. T012 to T015 are MG-4019, and each names the tasks there. The boxes stay open until a reader or a test log answers for them.

## Phase 1: Setup

- [ ] T001 Confirm on main: MG-3080's `mg3080_audit_cost_check` (tests/core/CMakeLists.txt:2525-2529, sub-cases `ac1` and `host`) and MG-1336's `journalRequestDetails` in include/midigenesis/ai/budget_journal.h; if MG-1336 is missing, do part 1 without Phase 4 (US3) and report it

## Phase 2: User Story 1 - honest cost cells, already built (P1)

**Independent test**: `backlog.cap_0052.ac01_*` and `backlog.cap_0052.ac05_*` pass with no code change.

- [ ] T002 [P] [US1] Register `backlog.cap_0052.ac01_show_cost_accepted_output` in tests/core/CMakeLists.txt beside `backlog.rr19_0014.ac01`: `COMMAND mg_core_tests mg3080_audit_cost_check ac1`, `PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check ac1: OK"`, `TIMEOUT 300`, with a comment naming MG-1338 AC-1 and MG-3080
- [ ] T003 [P] [US1] Register `backlog.cap_0052.ac05_show_cost_accepted_output` in tests/cli/CMakeLists.txt beside `backlog.rr19_0014.ac01_host`: `COMMAND mg_core_tests mg3080_audit_cost_check host $<TARGET_FILE:midigenesis_studio_core> "${CMAKE_CURRENT_BINARY_DIR}/cap_0052_ac05_host"`, `PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check host: OK"`, `TIMEOUT 300`, comment naming MG-1338 AC-5 (rule-8 extension of MG-677) and MG-3080

## Phase 3: User Story 2 - duplicate role budgets (P1)

**Independent test**: `backlog.cap_0052.ac03_show_duplicate_role_budget_configura` passes.

- [ ] T004 [US2] Declare `DuplicateRoleGroup {session, key, roles}`, `foldRoleKey(std::string_view)` ("ASCII lower case, outer spaces trimmed") and `duplicateRoleBudgets(session, const std::vector<ProviderBudgetRecord>&)` (groups of at least 2, roles sorted) in include/midigenesis/workspace/role_budget_diagnostics.h; implement in src/workspace/role_budget_diagnostics.cpp (pure, Qt-free; picked up by the module glob, re-run the configure preset)
- [ ] T005 [US2] In `sessionJson` (src/cli/studio/studio_provider.cpp:657) read `ledger.roleBudgets(b.sessionLabel)` and add `j["diagnostics"]` after `refused_proposals_total`: one `{code: "studio.budget.duplicate_role", session, key, roles}` per group, an empty list otherwise; add one text line per diagnostic; no exit status change; update the `budget show` schema text and help row (line 905)
- [ ] T006 [US2] Create tests/cli/studio/provider/duplicate_role_check.cpp (in-process through `mg_studio_cli`, like refused_proposals_check.cpp): sub-cases pair (`lead_composer` and `Lead_Composer ` → one diagnostic naming both), no pair (`lead composer` vs `lead_composer` → none), planted skip (a view without the check fails the answer key)
- [ ] T007 [US2] Register program `studio_budget_duplicate_role_check` (link `mg_studio_cli mg_core`, `mg_apply_flags`) and row `backlog.cap_0052.ac03_show_duplicate_role_budget_configura` in tests/cli/studio/provider/provider.cmake beside `core.studio_budget_refused_proposals`, `PASS_REGULAR_EXPRESSION "studio_budget_duplicate_role_check: OK"`, `TIMEOUT 300`

## Phase 4: User Story 3 - held reservations, share and ring apart (P2)

**Independent test**: `backlog.cap_0052.ac04_show_share_ring_reservation_separate` passes. Needs MG-1336 on main.

- [ ] T008 [US3] Add `heldShareReservations(const QString& spendFile)` to tests/tools/real_validation.cpp next to `spendPending` (line 512): a `dispatch` line without a later `result` for its `id` is held; fields `id`, `utc` ("`missing`" when absent), `held_micros = worstMicrosOf(worst_usd)`, `role` ("" when absent), `provider`; unreadable lines recorded by 1-based line number; resolution from `journalRequestDetails` over the bytes of `spendFile + ".journal"` matched by request name: final settle → `journal_settled`, reserved/dispatched/uncertain → `awaiting_result`, journal unreadable or without the request → `journal_missing`
- [ ] T009 [US3] In `cmdSpendTotal` (tests/tools/real_validation.cpp:9440-9530) add `shares.<share>.held[]` and `shares.<share>.unreadable_lines`, one text line per held reservation with its next step (contract text), the text line `key ring held: attributed <usd>, unattributed <usd>` (or `overattributed <usd>`), and under `key_ring`: `reserved_by_key[]` from the ledger's keys, `held_attributed_micros` (held share requests with provider `claude`), `unattributed_micros` (>= 0) and `overattributed_micros` (>= 0), and `open_carryovers[]` when the ledger has MG-1377's `carryovers`; keep every existing field, line and exit code; never write the spend file, the journal or the ledger
- [ ] T010 [US3] Create tests/qt/test_real_validation_spend_held.cpp (QtTest, offscreen, mock only): planted share spend file with two held and one settled request, a journal settling one of the held, a planted ring ledger with an extra reserve on one key; run `spend-total --mock yes --key-ring-ledger <planted> --out <tmp>`; compare `held[]`, resolutions and ring fields with the answer key; plant: a view that prints only `reserved_usd` fails the key; an old dispatch line without `utc` shows `missing`; a journal without the request gives `journal_missing`; the SHA-256 of the spend file, journal and ring ledger are equal before and after the run (FR-011)
- [ ] T011 [US3] Link `test_real_validation_spend_held` to `mg_real_validation` in tests/qt/CMakeLists.txt beside test_real_validation_budget (line 384) and add `add_test(NAME backlog.cap_0052.ac04_show_share_ring_reservation_separate COMMAND test_real_validation_spend_held)` with `ENVIRONMENT QT_QPA_PLATFORM=offscreen` and `TIMEOUT 600`

## Phase 5: User Story 4 - cost per attempted and accepted song (P3) [split]

**Independent test**: `backlog.cap_0052.ac02_show_cost_valid_output` passes. Needs MG-1376 on main.

- [ ] T012 [US4] [split] (done as MG-4019, its T002 and T004 to T009) Declare `SongCostRow`, `LatencyDist {count, min, p50, p90, max, missing}`, `SongCostView`, `songCostView(runDir, usePicks)` and `songCostJson()` in include/midigenesis/orchestration/factory_song_cost.h; implement in src/orchestration/factory_song_cost.cpp on MG-1376's `acceptedCosts()`: attempted songs = accepted + `discards.cells`; per attempted = total / attempted; per accepted = MG-1376's figure (undefined with reason "no accepted songs" at 0); per attempt latency `ended_at - started_at` from each `cells/NNN/attempt-K/record.json`, missing when `ended_at` is absent; nearest-rank p50/p90; per-route rows for `api`, `cli`, `mock` from `route_actual`; "at least" carried from MG-1376
- [ ] T013 [US4] [split] (done as MG-4019, its T011) Add the read-only row `song-cost --run DIR [--picks] [--json]` to src/cli/factory_batch_cli.cpp and "song-cost" to `kBatch` (line 450), passing MG-1376's error codes through (exit 3), usage errors exit 2
- [ ] T014 [US4] [split] (done as MG-4019, its T003, T005 and T007) Create tests/core_standalone/factory_song_cost_check.cpp: planted run folder with 4 attempts over 3 cells, 2 accepted, 1 attempt on route `cli`; per attempted = total/3, per accepted = total/2, the `cli` attempt in every count and route row; latency equals the key; plants: division by attempts only, and dropping the `cli` attempt, both fail; a run with no accepted song gives "no accepted songs"
- [ ] T015 [US4] [split] (done as MG-4019, its T001) Register program `factory_song_cost_check` and row `backlog.cap_0052.ac02_show_cost_valid_output` in tests/privacy_provider.cmake (`PASS_REGULAR_EXPRESSION "factory_song_cost_check: OK"`, `TIMEOUT 300`)

## Phase 6: Polish

- [ ] T016 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the `budget show` and `spend-total` fields (and `factory song-cost` with the split); add tests/r6/end_user_paths/honesty-reasons.json rows only if `governance.r6_test_honesty` asks for them
- [ ] T017 Confirm no new output holds a prompt, answer, key, credential, e-mail or path: add a planted secret-like role text and spend file path to T006 and T010 and assert neither appears in the output
- [ ] T018 Build `mg_core_tests studio_budget_duplicate_role_check test_real_validation_spend_held midigenesis_studio_core` (and `factory_song_cost_check` with the split) and run the targeted regex above through the build and test tokens; report per test

## Dependencies

- T001 first. US1 (T002-T003) has no code dependency. US2 (T004-T007) is independent. US3 (T008-T011) needs MG-1336 on
  main. The split (T012-T015) needs MG-1376 on main. T016-T018 last.

## Parallel examples

- T002 and T003 edit different files and can be done together; T004 and T008 touch disjoint files.

## Implementation strategy

MVP: US1 aliases plus US2 (both independent of siblings). Then US3 once MG-1336 lands. The AC-2 split follows MG-1376.
