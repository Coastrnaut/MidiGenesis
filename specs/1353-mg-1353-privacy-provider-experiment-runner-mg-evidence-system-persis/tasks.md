# Tasks: Durable paid-lane cell outcomes, same-cell reruns and key fences (MG-1353)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lane-cell.md

**Test regex (targeted run)**: `^(backlog\.cap_0067\.ac0[1-6]_.*|evidence\.lane_switch.*|evidence\.r7_skeleton|governance\.(interface_index|r6_test_honesty|cmake_script_policy|r7_evidence_no_qt))$`

Build target: `mg_evidence` only. Spec ahead: a later build agent implements; nothing here is done yet. No task runs a
paid lane, mg_real_run, a CLI or a provider.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1353-mg-1353-privacy-provider-experiment-runner-mg-evidence-system-persis/RESUME.md

## Phase 2: Foundational

- [ ] T002 Create tools/evidence/lane_cell.cpp with a header comment citing MG-1353, MG-1220, MG-2092 and contracts/lane-cell.md; helpers: lane-log reader/appender in the `word key=value` format (LF lines, last line ends in a line break else 7 `evidence.lane_cell.damaged`), a cell reader for `mg.evidence.lane_cell/1` (fields `cell_id` non-empty text, `brief_id` text, `row`/`seed`/`order`/`attempt` integers, `settings` object, `backend` api|cli, `mock` bool, optional `key_label` text; else 7 `evidence.lane_cell.cell`), `safeName` of a cell id (same rule as lane_switch.cpp), and the lane-stopped test (last `lane_stop` vs `streak_clear` line)
- [ ] T003 Append the six `Command laneCell*Command();  // MG-1353 (lane_cell.cpp)` lines to tools/evidence/commands.h, the six `all.push_back(...)` lines to tools/evidence/commands.cpp and `lane_cell.cpp  # MG-1353: lane-cell record|resume|rerun|streak-clear|fence|fence-check` to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (shared lists, append only)
- [ ] T004 Create tests/evidence/lane_cell/lane_cell.cmake (first line `cmake_minimum_required(VERSION 3.25)`; `-DEXE -DSRC -DWORK -DCASE`; per-case copy of fixtures, snapshot helper proving refusals write nothing, prints `lane cell <CASE>: OK` only when every check passed) and register `foreach(_c ac01_record_outcome_class_paid_cell ac02_record_spend_refusal_retriable_cell ac03_rerun_spend_refused_cell_next_key ac04_fence_key_4_off_the_frozen_ledger_by ac05_a_run_of_consecutive_0_token_rc_3_re ac06_driver_level_mocked_400_test_in_the_)` as `backlog.cap_0067.${_c}` (LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "lane cell ac0N: OK") in tests/evidence/CMakeLists.txt (append only)
- [ ] T005 [P] Add mock-made fixtures in tests/evidence/lane_cell/fixtures/: `cell-a.json` (lane_cell/1, mock true, key_label key-3), `attempt-400/wire.jsonl` (dispatch + result `ok` false, `http_status` 400, `failure_message` "Your credit balance is too low", 0 tokens) and `result.json` (`mock` true), `attempt-ok/` (result ok, `response_model` pinned), `attempt-other-model/`, `attempt-429/`, `attempt-localcap/` (`failure_code` `budget.over_share`), `attempt-zero/` (no result lines), `lane-keys.json` (`mg.evidence.lane_keys/1`: ring [key-3, key-5] ledger frozen; P1 [key-4] ledger p1), `ledger-frozen-live.json` and `ledger-frozen-removed.json` (`format` `mg.keyring_ledger/1`, key-4 `removed` false / true), `lane-keys-two-writers.json`; no real request ids, accounts or keys

## Phase 3: User Story 1 - each attempt keeps its own outcome (P1)

**Goal**: create-only outcome records with class and wrong-model flag. **Independent test**: ac01.

- [ ] T006 [US1] Implement `lane-cell record` in tools/evidence/lane_cell.cpp: read `<attempt-dir>/wire.jsonl` (refuse damaged lines) and `result.json` `mock`; tokens = Σ(input_tokens + output_tokens) over result lines; outcome by the precedence "spend refusal (ok false, failed_before_sending false, http_status 400|402|403, failure_message contains credit balance|usage limit|spend limit|spending limit|usage_limit), then rate limit (http_status 429), then rc 0 → ok, then a dispatch without result → uncertain, else failed"; note `local_cap` for failure_code `budget.`/`keyring.`; `wrong_model` true/false/null against `--pinned-model`; refuse 7 `attempt_exists` when `cells/<safe id>/attempt-<N>.outcome.json` exists; `ledger::checkAppend` before any write; then `atomicWrite` the `mg.evidence.lane_outcome/1` record (fields of data-model.md, `wire_sha256`, never a message, request id or path), `ledger::append` the event (class → status map of research R4), append `cell_outcome ...` to the lane log
- [ ] T007 [US1] ac01 in tests/evidence/lane_cell/lane_cell.cmake: attempt 1 (400 credit) then attempt 2 (other model) of cell-a; both files exist, attempt-1 sha256 unchanged after attempt 2, `wrong_model` true on attempt 2, re-recording attempt 1 exits 7 `evidence.lane_cell.attempt_exists` with the snapshot unchanged; the records contain no "credit balance" text

## Phase 4: User Story 2 - resume reruns a credit-refused cell (P1)

**Goal**: resume never treats a refused cell as done. **Independent test**: ac02.

- [ ] T008 [US2] Implement `lane-cell resume` in tools/evidence/lane_cell.cpp: `--plan` array of `{"cell_id"}` in plan order; refuse 7 `lane_stopped` (last `lane_stop` after the last `streak_clear`, or a trailing zero-token streak reaching `--streak-limit` 1..20, default 3); per cell the highest-attempt outcome record → `run` | `rerun` (+ `next_attempt`) | `retry_same_key` | `double_halt` (via `ledger::doubleHalts` over the attempt ledger) | `done` (ok, failed, uncertain); text and `--json` output
- [ ] T009 [US2] ac02 in tests/evidence/lane_cell/lane_cell.cmake: cells ok / credit-refused / not started → exactly 2 listed (`rerun` attempt 2, `run`), ok cell `done`; a planted ledger with two spend refusals of one cell lists `double_halt`

## Phase 5: User Story 3 - same cell on the next key (P1)

**Goal**: reruns change only attempt and key. **Independent test**: ac03.

- [ ] T010 [US3] Implement `lane-cell rerun` in tools/evidence/lane_cell.cpp: refusals in contract order (`lane_stopped`, `not_spend_refused`, `rate_limit`, `no_key_map`, `fenced_elsewhere` from key-fences.jsonl, `spec_exists`); last key → append `lane_stop reason=no_next_key cell=<id>` and exit 5 `no_next_key`; else write `cells/<safe id>/attempt-<N+1>.json` (the cell with `attempt` N+1, `key_label` next key, `backend` api, `rerun_of_attempt` N, `attempt_outcome_sha256`) and append `cell_rerun ...`
- [ ] T011 [US3] ac03 in tests/evidence/lane_cell/lane_cell.cmake: rerun of cell-a refused on key-3 names key-5 and differs from the cell in exactly `attempt` and `key_label` (+ the two added rerun fields); compare against planted wrong specs (new seed; row 4) to show the check catches both; 429 outcome → 7 `rate_limit`; refusal on key-5 → 5 `no_next_key` with the lane_stop line; a stopped lane → 7 `lane_stopped`

## Phase 6: User Story 4 - zero-token streak stops the driver (P1)

**Goal**: AC-5. **Independent test**: ac05.

- [ ] T012 [US4] In `lane-cell record` (tools/evidence/lane_cell.cpp) count trailing `cell_outcome` lines with `rc=3 tokens=0` after the last `streak_clear`; `--streak-limit` 1..20 (default 3; else 2 usage); on reaching it append `lane_stop reason=zero_token_streak count=<n>` and exit 5 `zero_token_streak` (records kept); implement `lane-cell streak-clear --lane-log FILE --reason CODE` (CODE 1..40 of a-z0-9_; 7 `not_stopped` when not stopped)
- [ ] T013 [US4] ac05 in tests/evidence/lane_cell/lane_cell.cmake: three zero-token rc 3 attempts on three cells → third exits 5; an ok in between resets; resume and rerun refuse until streak-clear; planted fault "stop step skipped": a lane log with three zero-token `cell_outcome` lines and no `lane_stop` line still makes resume and rerun exit 7 `lane_stopped`

## Phase 7: User Story 5 - fence a key to one lane (P2)

**Goal**: AC-4. **Independent test**: ac04.

- [ ] T014 [US5] Implement `lane-cell fence` and `lane-cell fence-check` in tools/evidence/lane_cell.cpp per contracts/lane-cell.md: lane-keys.json validation (unique lanes, a key in at most one lane, a ledger label in at most one lane → 7 `two_writers`), `key_not_in_lane`, `fenced_elsewhere`, same-lane re-fence no-op; one `mg.evidence.key_fence/1` line (reason ≤ 200 chars, one line) + one `key_fence` lane-log line; fence-check reads each `--ledger LABEL=FILE` as plain JSON (`format` `mg.keyring_ledger/1`, `keys[].label`, `keys[].removed`), never writes it, refuses `fenced_key_live`, `unfenced_shared_key` (a key without a fence live in two ledgers), `unknown_ledger`
- [ ] T015 [US5] ac04 in tests/evidence/lane_cell/lane_cell.cmake: fence key-4 to P1 (one fence line, one lane-log line); fence-check with ledger-frozen-live.json → 7 `fenced_key_live` naming `frozen` and `key-4`; with lane-keys-two-writers.json → 7 `two_writers`; planted "fence step skipped": no fence line and key-4 live in both ledger-frozen-live.json and the P1 ledger → 7 `unfenced_shared_key`; with ledger-frozen-removed.json → `fence check: OK`; the ledger files' sha256 unchanged

## Phase 8: User Story 6 - mocked 400 in the post-run sweep (P2)

**Goal**: AC-6. **Independent test**: ac06.

- [ ] T016 [US6] ac06 in tests/evidence/lane_cell/lane_cell.cmake: chain record(attempt-400, key-3) → resume (`rerun` 2) → rerun (key-5 spec) → record(attempt-ok, attempt 2, key-5) → resume (`done`); end state: 2 outcome files, 2 attempt-ledger lines, attempt-1 file unchanged, the rerun spec's row/brief/seed/settings/order equal to cell-a's

## Phase 9: Polish

- [ ] T017 Confirm no new interface-index entry is needed (mg_evidence commands are not indexed) by running `governance.interface_index` in MODE=check; regenerate tests/resources/generated/reference/interfaces/interface-index.json only if it reports a defect
- [ ] T018 Run the targeted regex above through the test token and record pass/fail in specs/1353-mg-1353-privacy-provider-experiment-runner-mg-evidence-system-persis/RESUME.md

## Dependencies

T002–T005 before all stories; US1 (T006) before US2–US4 and US6 (they read outcome records); US4 extends T006;
US5 independent of US1–US4 except T010's fence read (T014 before T011's fenced case). US6 last.

## Parallel examples

T005 alongside T002–T004; T014 (fence) alongside T008 (resume) — same file, so split only by agent turns, not concurrently.

## Implementation strategy

MVP = US1 + US2 (durable outcome, resume). Then US3/US4 (rerun and stop), then US5/US6.
