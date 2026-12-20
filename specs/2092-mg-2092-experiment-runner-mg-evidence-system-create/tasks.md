# Tasks: Append-only attempt ledger per stage (MG-2092)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (CTest `backlog.cap_0488.ac01_append_attempt_attempt_ledger`).

## Phase 1: Setup

- [ ] T001 Read tools/evidence/lane_switch.cpp (announce writes and refusals), its test tests/evidence/cli_backend/switch.cmake, and the file helpers used there (readBytes, writeOut)

## Phase 2: Foundational

- [ ] T002 Create tools/evidence/attempt_ledger.h and attempt_ledger.cpp: `readLedger(runDir)` (file `attempts-ledger.jsonl`; absent = empty; damaged when a line is not a JSON object with schema `mg.evidence.attempt/1` or the file lacks a final LF → `evidence.attempt_ledger.damaged`, exit 7), `checkAppend(events, event)` (duplicate (cell, attempt, status) → `evidence.attempt_ledger.duplicate`; attempt lower than the highest already written for the cell → `evidence.attempt_ledger.order`), `eventLine(event)` (compact JSON, keys schema, stage, cell, attempt, status, backend, note, utc, LF) and `appendLedger(runDir, oldBytes, lines)` writing old bytes + new lines; add the source to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — the second attempt never replaces the first

**Independent test**: the switch part of the acceptance script.

- [ ] T003 [US1] Implement `attempt-ledger append` and `attempt-ledger list` commands in tools/evidence/attempt_ledger.cpp and register them in tools/evidence/commands.h and commands.cpp: run dir must exist (exit 3); stage "1-120 characters"; cell "1-200 characters"; attempt "1 to 99"; status "started, ok, failed, spend_refusal, rate_limit, announced, not_run"; backend "api, cli or none" (default none); note "at most 500 characters, one line"; utc = `--now` or the clock `YYYY-MM-DDTHH:MM:SSZ`; bad options exit 2 `evidence.usage.argument`; list returns `mg.evidence.attempt_ledger/1` {path, events, count}
- [ ] T004 [US1] In tools/evidence/lane_switch.cpp announce: read and check the ledger before any write (damaged, or attempt 2 `announced` already present → exit 7, nothing written); after the spec, marker and lane log, append attempt 1 (spend_refusal, api) unless an attempt-1 line exists for the cell, then attempt 2 (announced, cli), stage = lane, utc = `--now` or the clock

## Phase 4: User Story 2 (P2) — a damaged or repeated write is refused

**Independent test**: the refusal part of the acceptance script.

- [ ] T005 [US2] Write tests/evidence/g005/ledger.cmake: append attempt 1 → run the planted lane-switch announce (protocol, lane log with a stop line, cell spec, attempt-1 log built as in switch.cmake) → ledger has two lines, the first byte-identical to before; switch with no prior ledger writes both; damaged (truncated last line), duplicate and backward-attempt appends each leave the file byte-identical with their codes; a damaged ledger makes announce refuse with no spec, marker or lane-log write; an existing announce refusal (no stop line) writes no ledger; a third appended event keeps the first two lines byte-identical and `attempt-ledger list` returns three events in order; register `backlog.cap_0488.ac01_append_attempt_attempt_ledger` (label evidence, TIMEOUT 300) in tests/evidence/CMakeLists.txt

## Phase 5: Polish

- [ ] T006 Build mg_evidence through the build token and run `ctest -R "^backlog[.]cap_0488[.]ac01_append_attempt_attempt_ledger$|^evidence[.]cli_backend"`

## Dependencies

Setup → Foundational → US1 → US2 → Polish.

## Parallel opportunities

T003 and T004 touch different files after T002.

## Implementation strategy

MVP = US1; US2 proves the refusals. Commit after each phase.
