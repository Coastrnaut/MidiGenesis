# Tasks: FS-C fullsong records and resume

**Input**: specs/1134-mg-1134-fullsong-records-resume/ (spec.md, plan.md, research.md, data-model.md,
contracts/fullsong-records.md, quickstart.md)
**Prerequisites**: MG-1127 and MG-1133 are in the tree.

Owner rule of 2026-12-12 (build 1000, then test): every test below is written and compiled, not run. "Written, not run"
means the run is deferred to the final test run; a ticked test task never claims a pass.

Abbreviations: `rv` = tests/tools/real_validation.cpp, `t` = tests/qt/fs/fsc_records.cpp (new QTest program, one ctest
per slot), `cm` = tests/qt/CMakeLists.txt, `fx` = tests/fixtures/mg1134/, `core` =
src/orchestration/fullsong_records.cpp with include/midigenesis/orchestration/fullsong_records.h, `kc` =
tests/core_standalone/fullsong_records_check.cpp. Builds only through the build token.

## Phase 1: Setup

- [x] T001 Work on a branch that contains MG-1127 (integ/build-1000); confirm `fsa_route` and the `window_*` scripts are present in `rv`
- [x] T002 Add `fsc_records` to `cm` beside `fsa_route` (`mg_test_program(mg_qt_tests fsc_records qt/fs/fsc_records.cpp)`, links `mg_real_validation mg_core Qt6::Test Qt6::Core`, `MG_FIXTURE_DIR`) and five ctests `fullsong.fsc_resume`, `fullsong.fsc_result_fields`, `fullsong.fsc_kept_song`, `fullsong.fsc_qualify_mock` (`RUN_SERIAL TRUE TIMEOUT 300`) and `fullsong.fsc_qualify_local` (`TIMEOUT 900 SKIP_RETURN_CODE 77`), offscreen environment; skeleton `t` with helpers (temporary folder, `run()`, `spyZero()`, `readJson()`, `readLines()`)
- [x] T003 [P] Add `fx/aisong-fields.json` (the `generation` and `final` field names and JSON types from the aisong writer, research R4) and `fx/README.md` (what it pins, source lines, how to update)

## Phase 2: User Story 1 - resume continues the same cell (P1)

- [x] T004 [US1] Write slot `resume` in `t`: settings line first and flushed before the first dispatch; planted kill after the first answer (`--kill-send 1 --kill-ms 0`, in a child process) then rerun (replayed 0 sends, final song hash equals an uninterrupted run); `window_uncertain` rerun (0 resends, `real.uncertain`); mismatch table (variant, song cap, windows, model, repairs, tool turns, max tokens, effort: each exit 2 `real.checkpoint_settings_mismatch` naming the field, checkpoint bytes unchanged, no workspace or ledger file); missing line (exit 2 `real.checkpoint_settings_missing`); torn first line and two settings lines (exit 2 `real.checkpoint_settings_invalid`); `--kill-send` without `--mock yes` or `--checkpoint` (exit 2 `real.option_conflict`); both variants
- [x] T005 [US1] In `rv`: settings line struct and canonical text writer (data-model.md order; USD 6 fraction digits; flags `yes`/`no`; sha256 of system suffix and brief; no path) and the read-only check right after fullsong option parsing, before the workspace, chain, ledger or song folder (research R2); write and flush the line only for a new or empty file
- [x] T006 [US1] In `rv`: accept `--kill-send/--kill-ms` on fullsong only with `--mock yes` and `--checkpoint`, refusal `real.option_conflict`; M = 0 stops after the answer line, M > 0 after the dispatch line (research R8); add tests/tools/fsc_run_child.cpp (one mock fullsong command in its own process) and register it in `cm`

## Phase 3: User Story 2 - aligned record (P1)

- [x] T007 [US2] Write slot `result_fields` in `t`: an aisong mock record and a fullsong mock record (both variants) carry every field of `fx/aisong-fields.json` with its type; `generation.replayed`/`uncertain` present; every field of the record before this feature keeps name and value (compare with a run with the new blocks removed); a song-cap halt gives `partial` or `failed` with `generation.error` = `real.song_cap`
- [x] T008 [US2] In `rv`: build `generation` (status per FR-005, provider calls, tool calls, usage sums, replayed, uncertain, error) and `final` (revision, score hash, metrics, song_kept, songs_folder relative), `effort`, `latency_ms`, `truncated` and `cell_id` in the fullsong result writer only

## Phase 4: User Story 3 - kept song (P1)

- [x] T009 [US3] Write slot `kept_song` in `t`: `.mid` exists under `songs/<variant>/`, index row sha256 equals the bytes, re-import note count equals the final score's, a second run gets its own folder, a no-commit run writes nothing and records `song_kept` false, an unwritable songs root gives exit 3 (`real.record_write` since T034) with other files untouched
- [x] T010 [US3] In `rv`: call `g_songs.begin` for fullsong and `g_songs.keep(variant, briefId or "fullsong", seed or 0, model, finalScore, accepted answers in window order)` after the workflow when a song was committed (FR-005); map a failed keep to FR-007

## Phase 5: User Story 4 - qualification (P2)

- [x] T011 [US4] Write slot `qualify_mock` in `t`: per variant, a 2-window run (`--windows keys:` first two reference keys, `--repairs 1 --critique 0`), a planted kill and resume, then US1-US3 checks and 0 non-loopback transport attempts
- [x] T012 [US4] Write slot `qualify_local` in `t`: exit 77 with a reason unless `MG1134_LOCAL_QUALIFY=1` and `GET http://127.0.0.1:<port>/v1/models` answers; otherwise the same flow as T011 with `--provider local` and a pause file as the planted stop, every request to 127.0.0.1, pass on FR-001..FR-007 whatever `generation.status` the model reaches

## Phase 6: Polish

- [x] T013 [P] Pins and honesty: add pin rules for any sha256 literal in `t`/`fx` (`tests/fixtures/pins-manifest.json`, regenerate with goldens_update CLASS=pins) and an honesty reason for `mg_qt_tests fsc_records` if `governance.r6_test_honesty` asks
- [X] T014 Run the targeted tests through the test pool: `^fullsong[.]`, `^core[.]fullsong_records$`, `^gen[.]`, `test_real_validation`, `^cli[.]`, `^(governance|docs)[.]`; record results in quickstart.md (run deferred to the final test run)
- [ ] T015 Operator step (not an agent step): run `fullsong.fsc_qualify_local` once by hand with `MG1134_LOCAL_QUALIFY=1` when LM Studio is free; keep the log as local evidence; until then the local result is reported as skipped

## Phase 7: Foundation of the record files (blocks US5-US9)

- [x] T016 Add `core`: types (window record, request record, tool row, lineage note, usage row), `fullsongCellId`, `appendToolResultRow`, `rotateExisting`, `keepPrefix` ("at most 4096 bytes, cut on a UTF-8 boundary"); in src/orchestration/gen_receipts.cpp write through `appendToolResultRow`, and make `kGenReceiptKeepBytes` the same constant
- [x] T017 In include/midigenesis/orchestration/full_song_workflow.h and src/orchestration/full_song_workflow.cpp report `FullSongReport::windows` (window, provider or offline, attempts with text, issue codes and failure code, accepted answer, tool calls, outcome); `toJson` unchanged (research R9)
- [x] T018 Write `kc` (`core.fullsong_records`, registered in tests/workspace/CMakeLists.txt): planted windows, results and a final score with hand-written expected rows for every file; two identical notes; a tool-repeated note; a shortened note; one unexplained note; the class table; the usage row text; the summary with an unrun cell and a changed byte

## Phase 8: User Story 5 - one tool-result log (P1)

- [x] T019 [US5] Write slot `tool_log` in `t` (FR-010): rows equal tool calls per window and in order, long result kept to 4096 bytes with full hash and size, renamed old log, no log for `plan_only`
- [x] T020 [US5] In `rv`: wrap the tools of every provider window so that each call writes one `tool_result` row (API and CLI loop); GEN keeps its `gen_receipt` rows; rename an existing log at the start

## Phase 9: User Story 6 - lineage (P1)

- [x] T021 [US6] Write slot `lineage` in `t` (FR-011..FR-013): every exported note has one current record, `model_direct` with the accepted request id, `native_autonomous` for engine windows, manifest hashes equal the files, records of a run without a song
- [x] T022 [US6] In `core`: pool-based origins (research R12), overlap rewrites, multiplicity, the records folder writer and its manifest
- [x] T023 [US6] In `rv`: record requests (window, id, text hash, stop reason, usage, time, source), read the program's identity, write `records/` after the workflow, add `records` and `window_outcomes` to `result.json`, keep the manifest beside the song

## Phase 10: User Story 7 - usage rows (P2)

- [x] T024 [P] [US7] In include/midigenesis/ai/provider.h, src/qt/claude.cpp and src/ai/provider/stream.cpp: `cacheCreation1hInputTokens` and `serviceTier` (only `standard`, `priority` or `batch`), read when reported
- [x] T025 [US7] Write slot `usage_rows` in `t` (FR-014): 14-column header, one row per request, `e_micro_usd` equals the reserved worst case, `-` for a timed-out request, no row for a replay, no file for a local run
- [x] T026 [US7] In `core` the row and header text; in `rv` the wire-guard callback that appends to `usage.tsv` on a Claude API run

## Phase 11: User Story 8 - pause (P2)

- [x] T027 [US8] Write slot `pause` in `t` (FR-015): marker before the start (0 sends, exit 3, `restart_window`), marker set during a window (its answer saved, next window not started, one `paused` line), removed marker continues to the uninterrupted hash, refused without `--checkpoint` and on the CLI backend
- [x] T028 [US8] In `rv`: `--pause-file`, the check in the replay layer (research R14), the `paused` line, the `pause` block and the exit code

## Phase 12: User Story 9 - summary and file checks (P2)

- [x] T029 [US9] Write slot `summary` in `t` (FR-016..FR-018): two runs and one unrun cell, one changed byte gives exit 5, a lost songs folder is rebuilt with 0 sends and the same sha256, bad list exits 2
- [x] T030 [US9] In `core` the summary builder and the manifest check; in `rv` the `fullsong-summary` command with its strict option row

## Phase 13: Polish of the extension

- [x] T031 [P] Update docs/guides/privacy-security.md (what `records/`, `tool-results.jsonl` and `usage.tsv` hold) and the header comment of `rv`
- [x] T032 Build Release through the build token with no warning; merge integ/build-1000 (compiled: the targets this feature touches, `mg_core mg_qtsupport mg_real_validation mg_real_run fsc_records fullsong_records_check fsc_run_child`; the lead builds the whole tree)

## Dependencies

T001 → T002 → (T003 ∥ T004) → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014; T015 after T014.
T016 → T017 → T018 and T022; T020, T023, T026, T028 and T030 follow T010 (one file, `rv`) in that order; T024 before T026;
T032 last. T014 and T015 stay open until the tests may run.

## Parallel examples

T003 beside T004 (different files); T024 beside any `core` task; T031 beside the last tests. Within `rv` every task is sequential (one file).

## Implementation strategy

MVP is US1 (settings line and resume refusals), the paid-safety part; then US2 and US3 (records), then US5 and US6, which
unblock MG-1147 and MG-1149, then US7 (MG-1153), US8, US9 and qualification.

## Phase 14: Convergence

- [x] T033 In `rv`, when a Claude run starts in a folder that already has a wire log, add one `usage.tsv` row with `-` usage for every dispatch line that has no row (a process stopped with the request outstanding), and cover it in slot `usage_rows` per FR-014 (partial)

## Phase 15: second reader's findings (2026-12-12)

- [x] T034 In `rv`: `appendLine` returns a Status, writes through `platform::appendDurable` and starts a new line when needed; every caller handles a failure; nothing is sent when a dispatch line fails; no further request after a failed record; exit 3 naming the files (FR-019, FR-020)
- [x] T035 In `rv`: checkpoint lines that cannot be read make the requests they may name uncertain (FR-019)
- [x] T036 In `rv`: compare the spend file with its budget journal at the start (FR-021); a paid run needs `--checkpoint` (FR-022); the missing-settings refusal says what to do (FR-002)
- [x] T037 In `core` and `rv`: records after a workflow error (FR-011), the request id of a cut-off answer, usage rows from the request log, the renamed earlier `result.json` (FR-023)
- [x] T038 Write slot `write_failures` in `t` and the core check of the cut-off answer (planted failures through the durable-append fault switch; written, not run)
- [x] T039 One line in docs/guides/privacy-security.md: `snapshot.jsonl` and `supersede.jsonl` are always empty on this route

## Phase 16: second reader's findings on the money records (2026-12-12)

- [x] T040 In the budget journal: the request name on the reservation line, the added amount of a correction, the settlement written through to the disk; case `request_names` (FR-021, FR-024, FR-025)
- [x] T041 In `rv`: compare request by request, also with a missing spend file; `spend-total --reconcile-spend`; slot `reconcile` in `t` (FR-021, FR-024)
- [x] T042 In the stream reader, the two budget layers and `rv`: an error inside a started answer is charged and not sent again, reported usage comes first (FR-026); one planted test from the stream to the budget
- [x] T043 In the two answer readers: usage is reported only with both token counts (FR-027)
- [x] T044 In `rv`: the prompt size limit of a price (FR-028)
- [x] T045 docs/guides/privacy-security.md names the command; rows for the new tests in tests/test-audit.tsv

## Phase 17: an unrecorded cost is never silent (2026-12-12)

- [x] T046 In `core` and the snapshot store of the GEN replay: close each record file and check it afterwards (FR-029)
- [x] T047 In src/workspace/provider_budget.cpp: remember the unsettled attempt, try the recording again before the next send, refuse while it fails (FR-030)
- [x] T048 Show it: provider chain and outcome report, studio status bar, `studio role run`, campaign lane, resume result of `rv` (FR-030)
- [x] T049 Tests (written, not run): a port whose settlement fails, in tests/core_standalone/provider_budget_check.cpp and batch_campaign_check.cpp; the outcome report in tests/qt/test_provider_factory_outcome.cpp; a cut-off stream charged at its worst case in the workspace budget in tests/qt/test_streaming_claude.cpp (FR-026, FR-030, FR-031)

## Phase 18: last list before the merge (2026-12-12)

- [x] T050 In the two answer readers: the output count of a stream only from its closing message; an unusable cache count makes the usage not reported; cases in `usageNeedsBothCounts` of both tests (written, not run) (FR-027)
- [x] T051 In `rv`: `--checkpoint` also for paid bench and aisong runs, one check before the authorization; test `paidRunsNeedACheckpoint` in tests/qt/test_real_validation_authz.cpp (written, not run) (FR-022)
- [x] T052 In `rv`: the next step of the three refusals (FR-032); `--reconcile-spend` without a journal file, with a case in slot `reconcile` (written, not run) (FR-024)
- [x] T053 In src/ai/keys/key_ring.cpp: the ledger is on the disk before it replaces the old one (MG-871 amendment 001)
- [x] T054 One line in docs/guides/privacy-security.md: no key changes during a paid run
