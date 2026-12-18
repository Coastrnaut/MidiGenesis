# Tasks: Song factory detach, restart, watch, stall alarm, needs-a-person list (MG-3669)

**Input**: spec.md, plan.md, data-model.md, contracts/commands.md

## Phase 1: Foundational

- [x] T001 Declare the lock, event, status-table, watch and attention API in include/midigenesis/ai/factory.h and implement runner.lock ({pid, start_time, host, started_at, heartbeat_at}; takeover when "process gone or heartbeat older than 120 s", foreign host by heartbeat only, unreadable lock = held), appendEvent (events.log, append only) and writeStatusTsv (header `cell	title	state	class	attempts	last_change_utc	next_action`, one row per pool cell, `waiting` with no attempt) in src/ai/factory/factory_watch.cpp

## Phase 2: User Story 1 - detach and resume (P1)

- [x] T002 [US1] Wire runFactory in src/ai/factory/factory_run.cpp: take the lock (factory.runner_busy), recover attempts left `sending` to `uncertain` (code factory.runner_gone, next action `factory rerun --cell N`, never resent), log start/end/pause/stop/release_wait/takeover/uncertain events, heartbeat thread every 30 s (RunOptions seam), status.tsv after every event, release the lock at the end
- [x] T003 [US1] Add `--detach` in src/cli/factory_batch_cli.cpp/.h (HostRoutes gains an optional detacher; none in `midigenesis` → exit 7 naming midigenesis_ws) and src/cli_ws/factory_detach.cpp/.h (QProcess::startDetached of QCoreApplication::applicationFilePath() with the arguments minus --detach; prints `runner pid N` and the watch command; factory.detach_failed exit 2), wired in src/cli_ws/factory_host.cpp and src/cli_ws/CMakeLists.txt
- [x] T004 [US1] Add the surface_allowlist entry (src/cli_ws/factory_detach.cpp, QProcess, justification) to docs/architecture/threat-register.json

## Phase 3: User Story 2 + 3 - watch and stall (P1/P2)

- [x] T005 [US2] Implement watchOnce (counts per state, new event lines once by byte offset, end state and exit 0/3/4/5/6) and the stall rule (last progress = newest attempt start/end or runner start; only while the run is running with cells waiting; `stall.json` and one `stall` event per last-progress time; never acts) in src/ai/factory/factory_watch.cpp
- [x] T006 [US2] Add `factory watch --run DIR [--once] [--stall-minutes 1..240] [--stall-seconds N (tests)]` (poll 5 s) to src/cli/factory_batch_cli.cpp

## Phase 4: User Story 4 - needs-a-person list (P1)

- [x] T007 [US4] Implement attention(runDir, now) (cells held/uncertain/refused/failed; no consent; no fresh usage reading on the CLI route; pilot waiting; PAUSE/STOP; stall; dead runner; each with its next command; decides nothing) in src/ai/factory/factory_watch.cpp and `factory status --attention [--json]` in src/cli/factory_batch_cli.cpp

## Phase 5: Tests and docs

- [x] T008 [P] Core test tests/core_standalone/factory_watch_check.cpp registered as core.factory_watch in tests/core/CMakeLists.txt: busy lock, takeover (dead pid, old heartbeat), recovery to uncertain with 0 resends, status.tsv rows, events once, stall once, all seven attention kinds, `nothing needs a person`
- [x] T009 [P] Extend tests/cli/factory/test_factory_cli_route.cpp: `--detach` 3-cell fake run finishes (wait up to 60 s for status done), `watch --once` exit 0, `midigenesis ... --detach` exit 7, a silent_hang cell with `--stall-seconds 3` gives watch exit 6 and one STALL line (the hung child ended by its own wall limit afterwards)
- [x] T011 Owner decision 207 (FR-009): `--detach` passes `--unattended` to the runner; watch prints the completion line; attention adds a `completion` item below target; tests in factory_watch_check.cpp and test_factory_cli_route.cpp
- [x] T010 Document watch, attention, detach and the run-folder files in docs/cli/README.md; build Release and run `^(core\.factory_(watch|run)|cli\.factory_cli_route)$` through the test token

## Dependencies

T001 → T002 → T003/T005/T007 → T006 → T008/T009 → T010. T004 with T003.
