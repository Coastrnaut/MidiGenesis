# Tasks: Payload minimisation and leak checks through the F10 scanner (MG-1080)

**Input**: `specs/1080-mg-1080-payload-minimisation-leak-checks-through/`
**Tests**: required (SC-001..004); planted fake values built by concatenation; mock adapters; no network objects.
**Order**: after MG-1078 (spy) is implemented on this branch.

## Phase 1: Setup

- [x] T001 Register core program `leak_check_check` (cases `bounds`, `scan`) in `tests/orchestration/CMakeLists.txt` as CTest `core.record_text_bounds`, `core.leak_check`
- [ ] T002 Register `test_real_validation_leaks` in `tests/qt/CMakeLists.txt` (linked to `mg_real_validation`, `RUN_SERIAL TRUE`, `TIMEOUT 300`)

## Phase 2: Foundational

- [x] T003 [P] `include/midigenesis/ai/record_text.h`, `src/ai/record_text.cpp` (mg_core): `boundedRedacted(text, maxBytes, policy)` - redact, then cut at the last UTF-8 boundary <= maxBytes; withheld marker unchanged; bounds constants 400 / 128 / 2000
- [x] T004 [P] `include/midigenesis/ai/leak_check.h`, `src/ai/leak_check.cpp` (mg_core): `scanText(text, sessionSecrets)` -> findings {line, kind secret|email|path} from `secretscan::redactPatterns` per-line report counts plus listed secrets; never the value
- [x] T005 Tests in `tests/core_standalone/leak_check_check.cpp`: `bounds` (straddling secret at byte 400, multi-byte character at the cut, empty, secret-only, 9 MB withheld) and `scan` (each kind found, clean text 0, escaped and invisible-split forms found)
- [ ] T006 Spy request recorder in `tests/tools/real_validation.{h,cpp}`: `mgrv::recordedRequests()` copies system, turns and tool results of every request reaching a mock adapter (tests only)

## Phase 3: User Story 1 - Requests hold only consented categories (P1)

- [ ] T007 [US1] `tests/tools/real_validation.cpp`: pass the brief text and tool-result text through `redactText` (with session secrets) before they enter a request in `WindowContextProvider`, the aisong path and the production stage builders
- [ ] T008 [US1] Tests in `tests/qt/test_real_validation_leaks.cpp` case `requests`: >= 12 planted values of 5 kinds in title, track names, section labels, brief and a tool result; mock fullsong and aisong; `scanText` over every recorded request = 0 findings; no user name, host name, OS version, absolute out folder or project file name (string search with values read from the test process environment, never written to disk)

## Phase 4: User Story 2 - Records and logs never hold a secret (P1)

- [ ] T009 [US2] Replace `redactText(...).substr(0, n)` and raw writes in `tests/tools/real_validation.cpp` with `boundedRedacted` (wire `failure_message` 400, `request_id` 128, result/evidence/checkpoint/refusal text 2000, console echoes of provider text)
- [ ] T010 [P] [US2] `src/ai/audit.cpp`, `src/workspace/provider_audit.cpp`: bounded fields through `boundedRedacted` (request id 128 unchanged in value)
- [ ] T011 [P] [US2] `src/qt/claude.cpp`, `src/qt/llm.cpp`: failure messages pass `redactText` after `redactSecrets`; offline formatting test in `test_real_validation_leaks` case `adapters`
- [ ] T012 [US2] Tests case `records`: mock adapter echoing planted values in failure messages, request ids, status texts and replies; stdout/stderr redirected to temp files; scan every file in out/work + console = 0 findings except the allow-table entry (output folder name in console)

## Phase 5: User Story 3 - Long input bounded (P2)

- [ ] T013 [US3] Tests case `long`: 1 MB failure message with planted values at start/middle/end -> stored <= 400 bytes, 0 findings, < 2 s (Release; times printed); 9 MB reply -> withheld with `withheld: true` in the record

## Phase 6: Polish

- [ ] T014 Build (token) and targeted tests: `core.record_text_bounds`, `core.leak_check`, `test_real_validation_leaks`, `core.secret_scan_*`, `unit.test_privacy`, `test_real_song_production`, `^(governance|docs)\.`

## Dependencies

MG-1078 spy -> T006. Phase 2 -> US1-US3. US1 and US2 independent; US3 after T009.

## Parallel examples

T003 with T004; T010 with T011.

## Implementation strategy

MVP = US2 (record redaction and bounds); then US1, US3.

## Progress notes (2026-12-10, agent)

- Done: T001 (`core.record_text_bounds`, `core.leak_check`), T003 (`boundedRedacted`, bounds 400/128/2000 in
  include/midigenesis/ai/record_text.h), T004 (`scanText` over `secretscan::redactPatterns` + listed secrets), T005.
- Partly done: T009 (wire `failure_message` and `request_id` through `boundedRedacted`; other record text, evidence,
  checkpoint and console echoes still open), T010 (provider_audit request id; audit.cpp open).
- Open: T002, T006-T008, T011-T014.
