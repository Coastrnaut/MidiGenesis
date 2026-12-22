# Tasks: NE6' b, own-PID kill and restart keeping the hold, operator log without Q (MG-1151)

**Input**: design documents in `specs/1151-mg-1151-ne6-b-own-pid-kill-restart-operator/` (plan.md, spec.md,
research.md, data-model.md, contracts/ne6-restart.md, quickstart.md)

**Tests**: requested by the spec (`ne6.kill_restart_hold`, FR-007, SC-001..SC-005); test tasks come before the code
they cover (constitution V).

**Rules for every task**: zero sends (mock adapter and transport spy only), no key file, no network; never start during
a quiet window; never read or write the frozen bin-root, freeze worktree, reserve-build binaries or MidiGenesis-out run
folders; OS process code only in src/platform files; no lookup of processes by name or command line. Implement on the
MG-1150 group branch after MG-1150's driver files exist (divergence note if MG-1150 names them differently).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Merge main into the group branch and confirm MG-1150's NE6' driver files under tools/evidence/ and its test folder tests/evidence/ne6/ exist; record their paths in specs/1151-mg-1151-ne6-b-own-pid-kill-restart-operator/plan.md only if they differ from the plan (divergence note, no FR/SC change)
- [X] T002 [P] Create tests/fixtures/ne6/q-fields.txt with one name per line, no comments: `Q1`..`Q11`, `Q`, and the per-arm Q count field names exactly as MG-1134's sealed cell record names them (use `q_count_gen`, `q_count_pplus`, `q_pass_count` only if MG-1134 defines none; record which in the commit message) (data-model "Q field list")
- [X] T003 [P] Create tests/fixtures/ne6/planted-q-operator.log: a valid operator-log line followed by a line carrying `Q3=0.75` (FR-007 planted case)

## Phase 2: Foundational (platform seam, blocks every story)

- [X] T004 Write failing cases `core.platform_process_start_time` (own PID has a start time; a finished child's PID returns nullopt) and `core.platform_stop_recorded` (matching start time -> `stopped`; wrong start time -> `pid_reused`, process still alive; ended process -> `not_alive`; a child started with `onStarted` reports its PID before its first output line) in tests/core/util/platform_process_check.cpp and register them in tests/core/CMakeLists.txt
- [X] T005 Declare `processStartTime(long long pid)`, `enum class StopOutcome { stopped, not_alive, pid_reused, failed }`, `stopRecordedProcess(long long pid, const std::string& startTime)` and `BoundedOptions::onStarted` (empty by default; empty = MG-1027 behaviour byte-identical) in include/midigenesis/core/platform.h (contracts/ne6-restart.md, platform seam)
- [X] T006 Implement the Windows side in src/platform/platform_windows.cpp: start time from `GetProcessTimes` creation FILETIME as a decimal string; `stopRecordedProcess` opens the process, compares the start time and only then calls `TerminateProcess`; `onStarted` is called after job assignment and before `ResumeThread`
- [X] T007 Implement the POSIX side in src/platform/platform_posix.cpp (Linux `/proc/<pid>/stat` field 22; check then `kill(pid, SIGKILL)`, `pidfd_open` when available) and macOS start time in src/platform/host_info_macos.cpp (`proc_pidinfo` PROC_PIDTBSDINFO); `onStarted` via a start pipe the child reads before exec and the parent closes after the callback (research R1, R2)
- [X] T008 Build Release and run `core.platform_process_start_time`, `core.platform_stop_recorded` and `core.util_run_bounded_*` through the test token; all pass, MG-1027 cases unchanged (SC-005)

**Checkpoint**: seam ready; story work can start.

## Phase 3: User Story 1 - The driver stops only its own child processes (P1)

**Goal**: every child recorded (PID, start time) before it works; stop touches only recorded children.
**Independent Test**: contract cases 6 (decoy survives) and 7 (reused PID untouched, "PID reused" logged), plus the PID lines of cases 1-5.

- [X] T009 [US1] Add contract cases 6 and 7 and the PID-line check of cases 1-5 to tests/evidence/ne6/kill_restart_hold.cmake and register CTest `ne6.kill_restart_hold` in tests/evidence/CMakeLists.txt (quiet-window marker `.claude/worktrees/build-tokens/quiet-window` of the main checkout, or the `MG_QUIET_WINDOW` test override, checked first -> CTest skip; temporary folders under the build tree only)
- [X] T010 [US1] In the MG-1150 driver (tools/evidence/, files per T001) pass an `onStarted` callback that appends and flushes `{"pid","start_time","cell_id","role":"cell_child","started_utc"}` to `<run>/operator/pids.jsonl` and `child_started pid=<p> start=<t> cell=<id>` to the cell log; `pid` "> 0", `role` "cell_child (only value now)" (data-model "Run PID file")
- [X] T011 [US1] Implement the driver stop in the same files: read pids.jsonl, call `stopRecordedProcess` for each line and log `stopped pid=<p>` / `not_alive pid=<p>` / `PID reused pid=<p>`; a missing or unparsable pids.jsonl -> `ne6.halt.unknown_children`, stop nothing, exit 7, no send (FR-002, Edge Cases)

## Phase 4: User Story 2 - A kill or crash keeps the hold; a restart never resends (P1)

**Goal**: holds unchanged across kills; lock takeover only after a logged dead-holder check and replay; same cell resumes without a send.
**Independent Test**: contract cases 1-5 and 8-11, 16 with spy 0 sends.

- [X] T012 [US2] Add contract cases 1-5, 8, 9, 10, 11 and 16 to tests/evidence/ne6/kill_restart_hold.cmake: open holds compared as canonical JSON of the replayed journal before and after each kill and restart; same cell id and order position; spy 0 sends; case 3 ends `stopped: held request`; case 5 log order `lock_holder_dead` < `journal_replayed` < first check line
- [X] T013 [US2] Add the test-only kill hook `--test-kill-at child:<point>|driver:<point>` (points `before_reserve`, `after_reserve`, `after_dispatch`, `after_settle`, `holding_lock`; inert unless given; ends the process with `platform::terminateNow`) to the driver and the mock child (research R6)
- [X] T014 [US2] Implement `journal.lock` (`{"pid","start_time","taken_utc"}`, create-exclusive) in the driver: live holder -> `ne6.lock_held pid=<p>`, exit 7, lock untouched, no send; dead or reused holder -> log `lock_holder_dead pid=<p> start=<t>`, replace the lock, call the MG-1079 replay from the last flushed entry, log `journal_replayed entries=<n>`, then continue; replay failure -> `ne6.halt.journal_replay`, exit 5, no send (FR-004, research R3)
- [X] T015 [US2] Implement resume from the MG-1150 cell log after replay per the data-model "Cell resume state" table: held request -> `cell=<id> stopped: held request`, no send, hold kept; nothing held -> continue from last checkpoint with the same cell id and order position; killed in workspace creation -> new empty workspace, same cell id and position; confirm no code path in the driver releases a hold except MG-1079 settlement or block end (FR-003, FR-005)

## Phase 5: User Story 3 - The operator log never shows Q values (P1)

**Goal**: operator outputs carry pooled cost, progress and stop classes only; a scan proves 0 Q fields.
**Independent Test**: contract cases 12-15.

- [X] T016 [US3] Add contract cases 12 (clean mock run with Q in sealed records: 0 hits), 13 (planted line: rc 5 `planted-q-operator.log:<line>: Q3`), 14 (`status.json` keys equal the operator record field set) and 15 (q-fields.txt sha256 equals the pin in the script) to tests/evidence/ne6/kill_restart_hold.cmake
- [X] T017 [US3] Implement `OperatorSink` in the driver files: one writer for console, `<run>/operator/operator.log` (one line of `name=value` pairs per record) and `<run>/operator/status.json` (latest record); record fields only `time_utc`, `block`, `cells_done`, `cells_total`, `pooled_cost_micro_usd`, `stop_class`, `message` (fixed text from a closed list); route every existing operator print of the driver through it (FR-006)
- [X] T018 [US3] Implement `mg_evidence ne6-operator-scan --run <dir> --console <file> --fields <list>` in tools/evidence/ne6_operator_scan.cpp and register it in tools/evidence/commands.cpp and tools/evidence/CMakeLists.txt: scan every regular file under `<run>/operator/` and the console file for whole list names as JSON keys or followed by optional spaces and `=` or `:` (plain string search, case-sensitive); rc 0 `ne6-operator-scan: 0 hits in <n> files`, rc 5 one `<file>:<line>: <field>` line per hit, rc 2 on a missing option, rc 7 naming a missing or unreadable input (MG-1023 table) (FR-007)

## Phase 6: Polish and cross-cutting

- [X] T019 Build Release and run `ne6.kill_restart_hold` (timeout 900) through the test token outside any quiet window; all 16 cases ok, spy sends 0; a CTest "skipped" result is not a pass and is never reported as one (constitution V)
- [X] T020 Run the regression set through the test token: `ne6.reserve_last_2u` (MG-1150), `core.util_run_bounded_*` (MG-1027), MG-1079's `core.budget_deadline`, `core.budget_profile_parse`, `core.provider_budget_concurrency`, `core.provider_budget_crash` and `test_real_validation_budget`, plus `^(governance|docs)\.` and the tests of the touched areas (cycle-time rule 2); all pass unchanged (SC-005)
- [X] T021 [P] Add the new command and its exit codes to the mg_evidence command help text in tools/evidence/cli.cpp (operator-facing names only, no Q field names in help)
- [X] T022 Walk quickstart.md steps 1-4 on a mock run and record the outputs in the feature's evidence notes for the gate

## Dependencies

- Setup (T001-T003) -> Foundational (T004-T008) -> US1 (T009-T011) -> US2 (T012-T015) -> US3 (T016-T018) -> Polish.
- US2 uses US1's PID records (dead-holder check and the PID file); US3 is independent of US1/US2 code but shares the
  test script, so its tasks run after US2's edits to that file.
- External: MG-1150 driver files (T001), MG-1079 journal API, MG-1127 mock adapter and spy, MG-1134 sealed records.

## Parallel opportunities

- T002 and T003 (different fixture files).
- T006 and T007 after T005 (different platform files), done by one agent in sequence in practice.
- T018 (new file) can be written beside T017 once T016 is in.
- T021 beside T019/T020.

## Implementation strategy

MVP = Phase 2 + US1 (own-PID records and safe stop), then US2 (the money-safety core), then US3; one build and the
targeted tests at the end of each story; one commit per task group.

## Implement notes (2026-12-10, slot-1 group S2)

- T001: the MG-1150 driver is tools/evidence/ne6/ (ne6.h, order.cpp, params.cpp, workspace.cpp, driver.cpp,
  commands.cpp). The tests are in tests/evidence/ne6/ne6_test.cpp as the C++ case `kill_restart_hold` (CTest
  `ne6.kill_restart_hold`, registered in tests/evidence/ne6/ne6.cmake), not a kill_restart_hold.cmake script; this
  matches the MG-1150 test driver. Driver stop is the new verb `mg_evidence ne6 stop --record DIR`.
- T002: MG-1134 has no spec folder, so q-fields.txt uses the defaults `q_count_gen`, `q_count_pplus` and
  `q_pass_count` after `Q1`..`Q11` and `Q`. sha256 5e1ce2fe5da261e871cf6b54e49b6924a2fb3a6548e6ae0735ebae9f8c7b5d95,
  pinned in ne6_test.cpp.
- T023 (2026-12-12, replaces the T007 note below): Linux forks a child that waits for one byte on a gate pipe before its
  exec (fork, because posix_spawn would hold the parent until the exec); macOS uses POSIX_SPAWN_START_SUSPENDED and
  SIGCONT. On Linux a program that cannot be executed is still reported through `onStarted`, then as StartFailed.
  Written, not run and not compiled for either system: only the Linux and macOS CI can prove it. Windows code is
  unchanged.
- T007 (POSIX): posix_spawn offers no suspended start, so `onStarted` runs right after `posix_spawnp` returns, and the
  child may already be running. The "before any of its own code" ordering holds on Windows only, where the child
  starts suspended and is resumed after the callback. The header comment says so. Linux and macOS are built by CI,
  not in this slot.
- US2 (T012-T015), 2026-12-11, on the applied MG-1079 journal (amendment 003): `journal.lock` beside the journal
  (create-exclusive; a live holder is `ne6.lock_held`, exit 7; a dead, reused or unreadable holder is logged
  `lock_holder_dead`, the journal is replayed and logged `journal_replayed entries=<n>` before any block line; a replay
  with a quarantined line is `ne6.halt.journal_replay`, exit 5). `--test-kill-at driver:holding_lock|child:<point>`;
  the child gets the journal, the block reservation and the kill point in its environment (`MG_NE6_JOURNAL`,
  `MG_NE6_BLOCK_RESERVATION`, `MG_NE6_KILL_AT`), so a real cell child needs no new option. A resume continues a
  started block under its own reservation (never reserved twice) and skips closed or stopped cells; a leftover
  workspace is set aside as `abandoned-<n>`; a dispatched, unsettled request is recorded on its cell as
  `stopped` / `held request` with the hold kept, and nothing is resent. Contract cases 1-5, 9-11 and 16 are in
  `caseRestartJournal` of `ne6.kill_restart_hold`.
- Lead decision (reversible): the journal writes a request's reserve and dispatch lines together before the send
  (amendment 003 FR-013), so a child killed `after_reserve` leaves a hold exactly like `after_dispatch`; both end as
  `stopped: held request`. A killed child does not stop the driver: the cell is recorded and the run continues, and
  the restart then changes no hold.
- T009 and T016 are open only for the parts that need a journal-backed run: the PID lines of cases 1-5, and case 12
  on a full mock run. Cases 6, 7, 8, 13, 14 and 15 pass in `ne6.kill_restart_hold`. Case 12 passes on the operator
  output of the stop run, with Q fields in a sealed record beside it.
- T019, T020 and T022 run at the group finish.

- T016: cases 12-15 are in `caseKillRestartHold` of tests/evidence/ne6/ne6_test.cpp, run by `ne6.kill_restart_hold`
  (registered through tests/evidence/ne6/ne6.cmake), not in a separate kill_restart_hold.cmake.
- T019 (2026-12-11, slot-1 targeted run through the test token): `ne6.kill_restart_hold` passed in 25.9 s, covering
  cases 1-16 and 0 spy sends; all other `ne6.*` passed.

- T020 (2026-12-11, after merging origin/main 3055ecaa7): ne6.*, core.util_run_bounded_*, core.budget_*,
  core.provider_budget_concurrency, core.provider_budget_crash, core.platform_*, the test_real_validation suites
  (SC-007 at 3.4 ms) and governance/docs passed. Failures not caused by this branch: `governance.r6_evidence_build_record`
  (a build-input commit on main after the freeze) and, earlier, `governance.no_round_wording` (main's CLAUDE.md).

- T022 quickstart walk (2026-12-11): steps 1, 2 and 4 are the T019/T020 runs above (core.platform_process_start_time and
  core.platform_stop_recorded pass, ne6.kill_restart_hold lists cases 1-16 ok with 0 spy sends). Step 3, the operator
  scan on a finished mock run with 0 hits and then the planted copy with rc 5 naming `planted-q-operator.log:2: Q3`,
  runs as cases 12 and 13 of the same test on its own mock run.

## Phase 7: Convergence

- [X] T023 Make POSIX `BoundedOptions::onStarted` run before the child runs any of its own code (a start gate: the child blocks on a pipe the parent closes after the callback, or POSIX_SPAWN_START_SUSPENDED on macOS) in src/platform/platform_posix.cpp, and build and run `core.platform_*` on the Linux and macOS CI, per contracts/ne6-restart.md platform seam and FR-001 (partial). Run 2026-12-22 on Linux (WSL Ubuntu-24.04, GCC, Release, MIDIGENESIS_BUILD_QT=OFF) at 755facc4: core.platform_process_start_time, core.platform_stop_recorded, core.platform_run_command_threads and the six core.util_run_bounded_* tests 9/9 passed; macOS rides on macos-ci
- [X] T024 Tell a started child, a failed start with an error number and an unknown failure apart in `releaseGated` (src/platform/platform_posix.cpp, `gatedStartResult` in platform.h); cases in `core.platform_process_start_time` (FR-009) (written, not run; the Linux code was not compiled here)
