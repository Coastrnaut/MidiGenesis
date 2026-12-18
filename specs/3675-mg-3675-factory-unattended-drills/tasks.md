# Tasks: Song factory unattended-readiness safeguards and fault drills (MG-3675)

**Input**: spec.md, plan.md, data-model.md, contracts/runner.md
**Tests**: required (spec FR-009, User Story 6)

## Phase 1: Foundational

- [X] T001 Add to include/midigenesis/ai/factory.h: `kRecoverySchema` "mg.factory.recovery/1", RunOptions `binarySha256`, `consentMaxAgeSeconds` (86400), `quietDir`, `quietPollMs` (30000), `failWriteAt` (test only, 0 off); `UsageReading.sendsSeen` (-1 unknown) in include/midigenesis/ai/cli_send_guard.h; `ownsRunnerLock(runDir, epoch)`; `consentStale(...)` returning "" or the reason
- [X] T002 Create tests/core_standalone/factory_drills_check.cpp registered as core.factory_drills in tests/core/CMakeLists.txt (fake usage sources, mock route, planted files; prints `factory_drills_check: OK`)

## Phase 2: User Story 1 - one owner (P1)

- [X] T003 [US1] In src/ai/factory/factory_watch.cpp: stale claim taken by renaming it to `runner.lock.claim.stale-<pid>-<ns>` then creating it; `epoch` = previous + 1 (absent = 0) in runner.lock; read the lock back after writing (mismatch: factory.runner_busy); ownsRunnerLock; heartbeat and release refuse when not owner (MG-3669 amendment)
- [X] T004 [US1] In src/ai/factory/factory_run.cpp: keep the epoch from the take; check ownership before each send and on the heartbeat; on loss halt `stopped` with `factory.runner_superseded`, log `superseded`, never remove the lock; epoch in `runner_start`/`takeover` events
- [X] T005 [US1] Drills in factory_drills_check.cpp: 20 planted stale-claim races (two threads, distinct liveness pids) leave exactly one owner and the loser sends 0; a superseded runner starts 0 further sends and leaves the new lock byte-identical

## Phase 3: User Story 2 - consent and inputs (P1)

- [X] T006 [US2] writeConsent records `cli_version`, `binary_sha256`, `accepted_at`; consentStale(plan, cli_version, age, binary); the start gate on subscription routes pauses with `consent.stale` (reason in the message); the CLI passes its own executable's sha256 and `--consent-max-age-hours 1..168` (src/ai/factory/factory_run.cpp, src/cli/factory_batch_cli.cpp)
- [X] T007 [US2] Drills: stale by age, CLI version, plan and binary, each 0 sends; a changed pool after consent refused (factory.mixed) with 0 sends

## Phase 4: User Story 3 - settlement and freshness (P1)

- [X] T008 [US3] Per-send sequence: the runner counts started sends (attempt records at start plus its own) and stamps each source reading under the start mutex; `factory usage` writes `sends_seen`; readingFresh uses the sequence when known (src/ai/cli_send_guard.cpp, src/ai/factory/factory_run.cpp, src/cli/factory_batch_cli.cpp)
- [X] T009 [US3] After-send settlement: ask the source after each subscription send; budget `usage_after`, `settled`; unsettled halts `paused`/`factory.usage_unsettled` (a spend stop wins) in src/ai/factory/factory_run.cpp
- [X] T010 [US3] Drills: a reader answering in the same second as a parallel send gives no usage_stale (jobs 4, 8 sends); missing and failing after-send readings give settled false and 0 further sends

## Phase 5: User Story 4 - recovery (P1)

- [X] T011 [US4] recoverSending writes recovery.json (`mg.factory.recovery/1`: state uncertain, code factory.runner_gone, recovered_at, runner_pid, epoch, next_action) and an event, never rewriting record.json; cellStates overlays recovery.json (src/ai/factory/factory_watch.cpp); src/orchestration/factory_record.cpp maps outcome `uncertain` to state `uncertain`
- [X] T012 [US4] Drills: kill during send (record byte-identical, uncertain, 0 resends, attention lists it); reply saved before the final write (write seam) recovers uncertain with reply.txt kept; first write fails gives 0 sends; per-song record uncertain mapping (tests/core_standalone)

## Phase 6: User Story 5 - quiet windows (P2)

- [X] T013 [US5] Quiet wait in the start gate (outside the start mutex): QUIET or gate.lock in `quietDir` holds starts; `quiet_wait`/`quiet_end` events with `YYYY-MM-DD HH:MM EST`; STOP/PAUSE end the wait; CLI `--quiet-dir` or MG_BUILD_TOKEN_DIR (src/ai/factory/factory_run.cpp, src/cli/factory_batch_cli.cpp); drill: 0 sends while present, both lines logged

## Phase 7: User Story 6 and polish

- [X] T014 [US6] Remaining drills on the CLI route in tests/cli/factory/test_factory_cli_route.cpp: malformed reply, fake usage limit, fake refusal, hang_tree child ends (job-object start window, known limitation); update existing expectations for usage_unsettled and consent fields
- [X] T015 Docs (docs/cli/README.md), amendments specs/3656-mg-3656-factory-batch/amendments/001.md (R9-3) and specs/3669-mg-3669-factory-watch/amendments/001.md (claim fix); build Release and run `^(core\.factory_(run|watch|drills)|cli\.factory_cli_route|core\.cli_send_guard|cli\.factory_record)$` and agent-ninja-product through the test token; record results here

## Dependencies

T001-T002 first; US1-US5 phases are independent after that (US3 and US2 both touch the start gate: do US2 before US3);
T014-T015 last.

## Implementation strategy

MVP: US1 (ownership). Then US2-US4 (P1), US5, drills and docs.

## Implementation notes (2026-12-17)

- T001: the running program's sha256 reuses MG-3679's `RunOptions.programSha256` (no separate field); `writeConsent`
  defaults it to "unknown", the same default the runner uses, so library callers without a program compare equal.
- T003: the lock carries an owner token (pid, steady-clock time and a take count) besides `epoch`; ownership is judged by
  the token, which is stricter than pid + epoch.
- T008: a reader's reading is stamped with the send count under the start lock; with parallel starts a typed-in reading
  is refused stale by count or the run pauses unsettled, whichever comes first (both named refusals, one send).
- Owner decision 218: a `/usage` text reading is recorded as `usage_source: cli-usage-text` with `source_documented: false`.
- STOP, PAUSE, QUIET and gate.lock are read without throwing; an unreadable file holds the run.
- T014: the CLI route drills cover the usage-limit, refusal and malformed fixtures and `hang_tree` (job-object start
  window, known limitation in docs/cli/README.md), plus consent stale by binary and the age-limit range.

## Phase 8: Convergence

- [ ] T016 List a stale consent (status code consent.stale: age, CLI version or binary) in `factory status --attention` with `factory consent` as the next command, in src/ai/factory/factory_watch.cpp per FR-003 (partial)
- [ ] T017 Judge the attention usage item by `sends_seen` when the reading has one, and list an unsettled receipt (status code factory.usage_unsettled), in src/ai/factory/factory_watch.cpp per FR-010 / FR-004 (partial)
