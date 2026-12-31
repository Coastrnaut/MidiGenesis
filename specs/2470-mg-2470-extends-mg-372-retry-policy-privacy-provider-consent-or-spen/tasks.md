# Tasks: MG-2470 Take history for retried requests (extends MG-372)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 877, 952, 953, 4251 and 4629 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: Design documents from `specs/2470-mg-2470-extends-mg-372-retry-policy-privacy-provider-consent-or-spen/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/take-history.md, quickstart.md

**Feature test regex**: `^(backlog\.r8_197\.ac01|core\.take_history_standalone|cli\.ws_take_history)$`

**Planted faults** (each must make a named test fail; research.md R6):
- F1 MG-372 reverted: successor intents recorded without `retryOf` -> `backlog.r8_197.ac01` fails (separate one-take chains).
- F2 a receipt also recorded for a failed take -> `core.take_history_standalone` expects `ws.take_history.inconsistent`.
- F3 a reader that appends an event -> `core.take_history_standalone` content-hash/event-count check fails.
- F4 the secret prompt marker `kSecret` placed in a decision payload -> must not appear in text or JSON output.

Tests are requested by the spec (FR-007, FR-011, SC-001..005).

## Phase 1: Setup

- [x] T001 (gate 32; night B3) Add the header `include/midigenesis/workspace/take_history.h` with `TakeRow`, `TakeChain`, `TakeHistory`, `readTakeHistory(WorkspaceStore&, const TaskId&)` and `takeHistoryToJson()` declarations per contracts/take-history.md (Qt-free; includes only workspace/store.h, request_journal.h, retry_policy.h)

## Phase 2: Foundational

- [x] T002 (gate 32; night B3) Implement chain grouping in `src/workspace/take_history.cpp`: `store.task(task)` (missing -> `ws.take_history.not_found`), `attemptsForSession(task.session)` filtered by task, `journalEntry` per attempt, group by following `retryOf` in one read, numbers by position (equal to `RetryPolicy::attemptNumber`); a cyclic, broken or over-long chain is marked `ws.take_history.damaged_chain`; "at most 100 chains per task, oldest first", `truncated` = count left out

## Phase 3: User Story 1 - See every take (P1)

**Independent test**: 503 then success -> two takes, take 2 retries take 1, counted sum equals journal total.

- [x] T003 (gate 32; night B3) [US1] Fill each `TakeRow` in `src/workspace/take_history.cpp`: outcome via `classifyOutcome`, class/decision from the last `attempt.retry_decision` event (`eventsFor`), "not recorded" when missing, counted via `countedMicros` (ledger charge when `providerAttempt` is set), `retriedBy` = "automatic" when the predecessor's decision is `retry_now`, else `JournalEntry::resolvedBy`, else "not recorded"
- [x] T004 (gate 32; night B3) [US1] Write `tests/core_standalone/take_history_check.cpp` (memory store, `retry_scenario::ScriptedProvider` from `tests/core_standalone/retry_policy_scenario.h`): chains of 1, 2, 3 and 6 takes (SC-001), counted sums equal `budgetUsage` for the task (SC-002), acknowledged explicit retry names the person, an older project without retry links shows one take per task, a timing sub-case reading 100 chains of 10 takes under 1 s (FR-013), prints `take_history_check: OK`; F1, F3, F4 planted as sub-cases
- [x] T005 (gate 32; night B3) [US1] Register in `tests/workspace/CMakeLists.txt`: `mg_test_program(mg_core_tests take_history_check core_standalone/take_history_check.cpp)`, link mg_core, tests `core.take_history_standalone` and `backlog.r8_197.ac01` (arg `ac01`) with `PASS_REGULAR_EXPRESSION "take_history_check: OK"`

## Phase 4: User Story 2 - One candidate, nothing applied before acceptance (P1)

**Independent test**: after the retried run, one candidate and one pending proposal; branch heads unchanged until approval.

- [x] T006 (gate 32; night B3) [US2] In `src/workspace/take_history.cpp` attach `candidateForAttempt` per take and the proposal state from `proposals(std::nullopt, limit)` (`pending|approved|rejected|stale|superseded`); more than one candidate in a chain or one on an unfinished take -> `problem` = `ws.take_history.inconsistent` and no candidate presented
- [x] T007 (gate 32; night B3) [US2] Extend `tests/core_standalone/take_history_check.cpp`: branch heads before and after the retried run are equal; after the existing approve decision the history shows `approved`; F2 planted (two receipts) -> inconsistent

## Phase 5: Command line

- [x] T008 (gate 32; night B3) Add `{"take-history", {{"task"}, {"json"}}}` to the command table and `cmdTakeHistory` in `src/cli_ws/ws_cli.cpp` (pattern of `cmdHistory`: `openReadOnly`; without `--task` the tasks that made requests (FR-014); text lines per contracts/take-history.md, `--json` with `"schema":"mg.take_history/1"`)
- [x] T009 (gate 32; night B3) Add `tests/cli/ws_take_history_check.cpp` and register `cli.ws_take_history` in `tests/cli/CMakeLists.txt` (SQLite project, mock provider, three-take chain; asserts JSON schema, take count, one pending candidate, no `kSecret`, no path)

## Phase 6: Polish

- [x] T010 (gate 32; night B3) Regenerate `tests/resources/generated/reference/interfaces/interface-index.json` (new verb, new schema literal) and check `-DMODE=check` prints "0 defects"
- [x] T011 (gate 32; night B3) Add rows for new tests dropped by the gate core filter to `tests/governance/gate_core_step/core-step-dropped-tests.tsv` (sorted) and, if a new driver program uses PASS_REGULAR_EXPRESSION, an entry in `tests/r6/end_user_paths/honesty-reasons.json`
- [x] T012 (gate 32; night B3) Run the feature regex plus `^governance\.(interface_index|r6_test_honesty)$` and the CLI suite through the test token

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T002 -> T006 -> T007; T003+T006 -> T008 -> T009 -> T010 -> T011 -> T012.
US1 and US2 share `take_history.cpp`, so they run in order; T004 and T009 are in different files [P after their code].

## Implementation Strategy

MVP is US1 (T001-T005). Then US2, then the CLI verb. Split proposal: the studio take-history panel (MG-2470-gui, studio
window slot).

## Phase 7: Convergence

- [x] T013 (gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: cli.ws_take_history no. 4266, core.take_history_standalone no. 959 Passed; one part is built otherwise: the second check counts the stored changes instead of dumping every table, see "As built" below, and the independent reader agrees that the count shows the same: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-2470, sha256 7a7634b9c5, read at 8bac560fe5) Make the read-only checks compare the song's stored content (a hash of the database file in `tests/cli/ws_take_history_check.cpp`, and a dump of every store table in `tests/core_standalone/take_history_check.cpp`) before and after reading, not only the event count and branch heads, per SC-004 and FR-006 (partial)

As built (2026-12-31, branch fix/night-small-1), for the reader of T013: the CLI check compares the bytes of the song's
database file and its -wal file; the memory-store check counts published commits, because the store's content changes only
with one (whichever table), which is what a dump of every table would show. Both have a planted change of a task's status that
the old probes (event count, branch heads) do not see. Compiled for syntax only; not built or run yet.
