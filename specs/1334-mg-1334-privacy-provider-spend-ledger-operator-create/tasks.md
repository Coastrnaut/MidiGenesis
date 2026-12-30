# Tasks: One spend stream per concurrent paid lane (MG-1334)

**Targeted tests** (agent, after the final `git merge main`, through the test token):
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0048\.ac01_run_concurrent_spend_stream_own_ledg|evidence\.run_preflight_selftest|backlog\.cap_0272\.ac03_run_from_freeze_record|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$"`
plus `ctest --preset agent-ninja-product` (the change touches tests/ and CMake files).

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/spend-stream.md, quickstart.md
**Never**: a live run, a provider call, a key read or any spend; every test uses planted streams folders, planted
profiles and journals and `mg_evidence_standin_cli`. Paid lanes stay owner/operator-run.

## Phase 1: Setup

- [X] T001 (2026-12-24: spend_stream.cpp.obj compiled in slot-5 build2) Add `spend_stream.cpp` to the `mg_evidence_lib` source list beside `lane_switch.cpp` in tools/evidence/CMakeLists.txt
- [X] T002 (2026-12-24: `stream` commands run from the built mg_evidence in cap_0048, Passed) Declare `Command spendStreamCommand(); // MG-1334 (spend_stream.cpp)` in tools/evidence/commands.h and add one registry row `stream` in tools/evidence/commands.cpp (append only; the file is shared with every mg_evidence id)

## Phase 2: Foundational

- [X] T003 (2026-12-24: compiled, build2 rc 0) Create tools/evidence/spend_stream.h with `struct StreamRecord { lane, key, ledger, runLock, createdUtc }`, `struct StreamCap { capMicros, capUsd, approval, createdUtc }`, `std::optional<StreamRecord> readStream(const fs::path& streamDir, std::string* error)`, `std::optional<StreamCap> readStreamCap(const fs::path& streamDir, std::string* error)`, `std::string streamLockName(const std::string& lane)` (returns `MidiGenesisSpendStream-<lane>`) and `bool validLaneName(const std::string&)` ("1..32 of `[a-z0-9-]`, equals the folder name")
- [X] T004 (2026-12-24: cap_0048.ac01 Passed, testA2) Implement the readers in tools/evidence/spend_stream.cpp: schema `mg.evidence.spend_stream/1` and `mg.evidence.stream_cap/1` exactly; `ledger` must be the file name `ledger.jsonl` (no path part); `cap_usd` "> 0"; `approval` "1..400 bytes, non-blank, never secret-like"; any other shape returns nullopt with an error, never a repair

## Phase 3: User Story 1 - Create one stream per lane (P1)

**Goal**: `mg_evidence stream create` makes a stream's four isolated parts. **Independent test**: planted streams A
(`p1`, `key-4`) and B (`o`, `key-5`) differ in all four parts; `key-4` again is refused.

- [X] T005 (2026-12-24: cap_0048.ac01 create cases Passed) [US1] Implement `stream create --streams DIR --lane L --key-label LABEL --cap-usd C --approval TEXT [--clock T] [--json]` in tools/evidence/spend_stream.cpp: refuse (exit 7, `stream.<code>`, nothing written) `exists`, `lane_invalid`, `key_secret_like` / `approval_secret_like` (tools/evidence/secret.h `secretLike`), `cap_invalid`, `approval_missing`, `sealed_boundary` (the existing sealed-path check used by run_preflight.cpp), `key_fenced` (any sibling `stream.json` under DIR with the same key label, case-insensitive; the message names that lane)
- [X] T006 (2026-12-24: cap_0048.ac01 Passed; core.budget_journal_faults Passed) [US1] In the same create path write `stream.json`, `cap.json` and an empty `ledger.jsonl` via `mg::ai::BudgetJournal::create` (include/midigenesis/ai/budget_journal.h; kappa 1/1, global cap = llround(cap_usd * 1e6) micros, one pot named after the lane) into a temporary sibling folder `DIR/.L.tmp-<pid>`, then rename it to `DIR/L`; remove the temporary folder on any failure; print `stream create: <L> key <LABEL> cap <C> USD, ledger <path>, lock <name>`
- [X] T007 (2026-12-24: cap_0048.ac01 show case Passed) [US1] Implement `stream show --streams DIR [--json]` in tools/evidence/spend_stream.cpp: per stream lane, key, cap_usd, ledger, run_lock, lock `free`/`busy` (non-blocking `NamedProcessLock` try, released at once), used and remaining micros from a copy of the ledger (the `readSpend` copy pattern, tools/evidence/run_preflight.cpp:215); a damaged stream is listed with `error`; read-only
- [X] T008 (2026-12-24: cap_0048.ac01 Passed, testA2) [US1] Create tests/evidence/spend_stream/spend_stream.cmake (starts with `cmake_minimum_required(VERSION 3.25)`, ends with FATAL_ERROR when any case fails) with cases `create_two` (A and B; assert the four parts differ, ledger caps equal the cap files), `fence` (`p2` on `key-4` refused `key_fenced`, folder list unchanged), `again` (A again refused `exists`, A's three files byte-identical), `secret` (a key-like label refused, nothing written), `show` (two streams listed, both `free`)
- [X] T009 (2026-12-24: test listed and Passed, testA2) [US1] Register `backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg` in tests/evidence/CMakeLists.txt after `backlog.cap_0272.ac03_run_from_freeze_record`, same arguments pattern (`-DEXE`, `-DSTANDIN`, `-DSRC=${CMAKE_CURRENT_LIST_DIR}/spend_stream`, `-DPLANT`, `-DGIT`, `-DWORK=${CMAKE_BINARY_DIR}/evidence/spend_stream`), `LABELS evidence TIMEOUT 900`, comment `# MG-1334 (CAP-0048 AC-1)`

## Phase 4: User Story 2 - A paid run uses only its own stream (P1)

**Goal**: the preflight refuses a run whose profile names another lane's ledger. **Independent test**: planted `o`
profile naming `p1`'s ledger refused `stream_shared_ledger` before any step, nothing written.

- [X] T010 (2026-12-24: run_preflight_selftest Passed; plant key-fence-skipped red) [US2] Add the `stream` step in `checkProfile`'s paid branch in tools/evidence/run_preflight.cpp, after the `wrong_key` checks (~line 303) and before `readSpend`: with profile `stream`, read the spend journal folder's stream with `readStream`/`readStreamCap` (`stream_unreadable`); refuse `stream_shared_ledger` (record lane differs from profile `stream` or `lane`, or the journal file name differs from the record's `ledger`; message names both lanes), `stream_key_mismatch` (record key differs from profile `key`), `key_fenced` (profile `lane_keys` maps one label to two lanes), `over_stream_cap` (profile `cap_usd` strictly above the cap file); pass detail `stream <L> key <LABEL> cap <C> USD (own ledger, own lock)`
- [X] T011 (2026-12-24: run_preflight_selftest existing cases Passed, testA2) [US2] Old route in tools/evidence/run_preflight.cpp: a paid profile without `stream` keeps every existing check and adds the note `stream_unregistered: <lane> runs without a spend stream`; no verdict changes
- [X] T012 (2026-12-24: run_preflight_selftest Passed, testA2) [US2] Append cases `stream_shared_ledger`, `stream_key_mismatch`, `key_fenced`, `over_stream_cap`, `stream_unregistered` to tests/evidence/run_preflight/run_preflight.cmake on planted streams under `${WORK}`, each asserting the code, that the stand-in recorded zero sends and that no run folder was written; leave every existing case unchanged
- [X] T013 (2026-12-24: cap_0048.ac01 Passed; plant shared-ledger-accepted 2 of 2 red) [US2] Add case `shared_ledger` (AC-1 planted failure: two profiles, lanes `p1` and `o`, both naming `p1`'s `ledger.jsonl`; `o` refused, `p1` passes the preflight) to tests/evidence/spend_stream/spend_stream.cmake

## Phase 5: User Story 3 - One run per stream, streams independent (P2)

**Goal**: one holder per stream lock; other streams unaffected. **Independent test**: lock check on planted streams
reports distinct names, exclusive and independent locks.

- [X] T014 (2026-12-24: lock_check case Passed in cap_0048.ac01 after the std::async fix a2336a43d3) [US3] Implement `stream lock-check --streams DIR [--lane L]... [--json]` in tools/evidence/spend_stream.cpp per research R5 (main thread holds A; second thread must fail on A and succeed on every other lane; release all before exit); report `{"locks","distinct_names","exclusive","independent"}`; exit 0 only when all three are true
- [X] T015 (2026-12-24: busy case Passed in cap_0048.ac01) [US3] Implement `stream hold --streams DIR --lane L -- <command...>` in tools/evidence/spend_stream.cpp: take the lane's lock (`stream_busy` / `stream_lock_unavailable` as in T016), run the command as a child while holding it, release, return the child's exit code; it is the deterministic holder the tests use (no sleeps or races)
- [X] T016 (2026-12-24: cap_0048.ac01 busy/not_held Passed; plant run-lock-not-taken red) [US3] Take the stream lock in tools/evidence/run.cpp right after argument parsing and before the output folder is created (before the `runSharedPreflight` call at ~line 464) when `--profile` names a `stream`: `NamedProcessLock(streamLockName(lane)).acquire(false)`; refuse `evidence.refused.stream_busy` (held) or `evidence.refused.stream_lock_unavailable` (`createFailed()`); hold it until the command returns; with `--stream-held yes` instead require the lock to be held by another process and refuse `evidence.refused.stream_lock_not_held` when it is free
- [X] T017 (2026-12-24: evidence.run_all_* 7/7 Passed, testA2 and testC) [US3] Take the stream lock in tools/evidence/runall.cpp before `sharedRunChecks` (~line 317) with the same refusals, hold it for the whole run-all, and add `--stream-held yes` to the entries' `bins` (~line 410) when the profile names a stream
- [X] T018 (2026-12-24: cap_0048.ac01 Passed, testA2) [US3] Add cases `lock_check` (two streams: distinct, exclusive, independent), `busy` (`mg_evidence stream hold --streams DIR --lane p1 -- mg_evidence run ...p1 profile...` with the stand-in: the inner run is refused `stream_busy` with nothing written, while `stream hold --lane o -- run ...o profile...` runs normally) and `not_held` (`run --stream-held yes` with A free refused `stream_lock_not_held`; the same under `stream hold --lane p1` passes the lock check) to tests/evidence/spend_stream/spend_stream.cmake

## Phase 6: Polish

- [X] T019 (2026-12-24: governance.interface_index flags only mg.spend_tariff/1 of MG-1336; neither stream schema needs a row) Check `mg.evidence.spend_stream/1` and `mg.evidence.stream_cap/1` against tests/resources/generated/reference/interfaces/interface-index.json; add schema rows only if `governance.interface_index` requires them for mg_evidence schemas (mg_evidence commands are not listed there today)
- [X] T020 (2026-12-25: gate 4c, run 20261225T034316Z, is the product run and has the two feature tests, governance.interface_index and governance.r6_test_honesty; evidence.run_preflight_selftest and governance.cmake_script_policy Passed in windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's) Run the targeted tests above and `ctest --preset agent-ninja-product`; record the logs in the feature report; never run a paid lane

## Dependencies

T001-T002 → T003-T004 → US1 (T005-T009) → US2 (T010-T013) and US3 (T014-T018) in either order → T019-T020.
US2 and US3 both edit different files except tests/evidence/spend_stream/spend_stream.cmake (append separate cases).

## Parallel opportunities

T010-T012 (run_preflight.cpp, run_preflight.cmake) can run beside T014-T017 (spend_stream.cpp lock-check, run.cpp,
runall.cpp) once US1 is done.

## Implementation strategy

MVP: US1 + US2 (streams exist and the shared-ledger planted failure is refused); then US3 (run lock).

## Phase 7: Convergence

- [X] T021 (gate 30 on 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log (run 20261230T205951Z), sha256 cd67b8a57e: backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg no. 5071 Passed, case run_all_holds included) Add a run-all case on a planted stream: the lock is held from before the first entry to the end, a second run on the stream is refused stream_busy meanwhile, per FR-007 (missing) First half written 2026-12-30 (case run_all_busy: a run-all is refused stream_busy while the stream is held, and nothing is written). Second half written the same day (case run_all_holds): a whole run-all of three planted entries; while each entry runs, a second run-all on the stream is refused stream_busy and writes nothing, and the entry itself starts only because the run-all holds the lock; afterwards the lock is free. Passed by hand with older programs (C:/GIT/MidiGenesis-tmp/closeout/g30-1334-t021-by-hand.log) before the gate ran it.
- [X] T022 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg no. 5071 Passed) Show over_stream_cap and stream_key_mismatch in a test that runs in the gate's product step (or record that evidence.run_preflight_selftest's registered_run scope is the accepted proof) per FR-006 (partial) Written 2026-12-30 as case refusals of tests/evidence/spend_stream/spend_stream.cmake, which runs in the gate; open until a gate has run it.
- [X] T023 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg no. 5071 Passed) Same for the old route note stream_unregistered per FR-008 and SC-005 (partial) Written 2026-12-30 in the same case; open until a gate has run it.

## Gate 4c review (2026-12-25)

- T020 (closed later the same day from the CI full run): backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg, backlog.cap_0272.ac03_run_from_freeze_record, governance.interface_index and r6_test_honesty passed in gate 4c, but evidence.run_preflight_selftest and governance.cmake_script_policy are not in the gate's product run, and no feature report holds the logs.
- T021, T022, T023 open: the run-all lock case, the over_stream_cap/stream_key_mismatch gate test and the stream_unregistered gate test are not written.
