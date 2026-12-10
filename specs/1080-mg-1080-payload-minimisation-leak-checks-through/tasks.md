# Tasks: Payload minimisation and leak checks through the F10 scanner (MG-1080)

**Input**: `specs/1080-mg-1080-payload-minimisation-leak-checks-through/`
**Tests**: required (SC-001..004); planted fake values built by concatenation; mock adapters; no network objects.
**Order**: after MG-1078 (spy) is implemented on this branch.

## Phase 1: Setup

- [x] T001 Register core program `leak_check_check` (cases `bounds`, `scan`) in `tests/orchestration/CMakeLists.txt` as CTest `core.record_text_bounds`, `core.leak_check`
- [x] T002 Register `test_real_validation_leaks` in `tests/qt/CMakeLists.txt` (linked to `mg_real_validation`, `RUN_SERIAL TRUE`, `TIMEOUT 300`)

## Phase 2: Foundational

- [x] T003 [P] `include/midigenesis/ai/record_text.h`, `src/ai/record_text.cpp` (mg_core): `boundedRedacted(text, maxBytes, policy)` - redact, then cut at the last UTF-8 boundary <= maxBytes; withheld marker unchanged; bounds constants 400 / 128 / 2000
- [x] T004 [P] `include/midigenesis/ai/leak_check.h`, `src/ai/leak_check.cpp` (mg_core): `scanText(text, sessionSecrets)` -> findings {line, kind secret|email|path} from `secretscan::redactPatterns` per-line report counts plus listed secrets; never the value
- [x] T005 Tests in `tests/core_standalone/leak_check_check.cpp`: `bounds` (straddling secret at byte 400, multi-byte character at the cut, empty, secret-only, 9 MB withheld) and `scan` (each kind found, clean text 0, escaped and invisible-split forms found)
- [x] T006 Spy request recorder in `tests/tools/real_validation.{h,cpp}`: `mgrv::recordedRequests()` copies system, turns and tool results of every request reaching a mock adapter (tests only)

## Phase 3: User Story 1 - Requests hold only consented categories (P1)

- [x] T007 [US1] `tests/tools/real_validation.cpp`: pass the brief text and tool-result text through `redactText` (with session secrets) before they enter a request in `WindowContextProvider`, the aisong path and the production stage builders
- [x] T008 [US1] Tests in `tests/qt/test_real_validation_leaks.cpp` case `requests`: >= 12 planted values of 5 kinds in title, track names, section labels, brief and a tool result; mock fullsong and aisong; `scanText` over every recorded request = 0 findings; no user name, host name, OS version, absolute out folder or project file name (string search with values read from the test process environment, never written to disk)

## Phase 4: User Story 2 - Records and logs never hold a secret (P1)

- [x] T009 [US2] Replace `redactText(...).substr(0, n)` and raw writes in `tests/tools/real_validation.cpp` with `boundedRedacted` (wire `failure_message` 400, `request_id` 128, result/evidence/checkpoint/refusal text 2000, console echoes of provider text)
- [x] T010 [P] [US2] `src/ai/audit.cpp`, `src/workspace/provider_audit.cpp`: bounded fields through `boundedRedacted` (request id 128 unchanged in value)
- [x] T011 [P] [US2] `src/qt/claude.cpp`, `src/qt/llm.cpp`: failure messages pass `redactText` after `redactSecrets`; offline formatting test in `test_real_validation_leaks` case `adapters`
- [x] T012 [US2] Tests case `records`: mock adapter echoing planted values in failure messages, request ids, status texts and replies; stdout/stderr redirected to temp files; scan every file in out/work + console = 0 findings except the allow-table entry (output folder name in console)

## Phase 5: User Story 3 - Long input bounded (P2)

- [x] T013 [US3] Tests case `long`: 1 MB failure message with planted values at start/middle/end -> stored <= 400 bytes, 0 findings, < 2 s (Release; times printed); 9 MB reply -> withheld with `withheld: true` in the record

## Phase 6: Polish

- [x] T014 Build (token) and targeted tests: `core.record_text_bounds`, `core.leak_check`, `test_real_validation_leaks`, `core.secret_scan_*`, `unit.test_privacy`, `test_real_song_production`, `^(governance|docs)\.`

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

Implement pass (2026-12-10, speckit-implement): T002 `test_real_validation_leaks` registered (RUN_SERIAL, 300 s).
T006 `mgrv::testing::recordRequests` / `recordedRequests` (the scripted adapters, the production stage mock and the
probe adapters record system, turns, tool calls and results). T007 by one choke point instead of three builders: the
wire guard sends `minimisedRequest(...)` (system, every turn and tool result through `redactText` with the session
secrets) and the provider chains already apply `sanitizeRequest`; every route the paid tool sends through passes the
wire guard. T008 case `requests`: 12 planted values of 5 kinds (Anthropic-style keys, GitHub tokens, AWS key ids,
e-mails, Windows paths) in a mock aisong brief, a mock local fullsong and one wire request with a planted tool result;
0 findings and no user, host, kernel version or absolute output folder in any recorded request (title/track/section
names are not inputs of these commands; the brief and tool result carry them). T009 checkpoint request id and failure
message, result `error_message`, campaign errors, revision reasons, the resolve console line, the aisong brief record
and the wire `stop_reason` through `boundedRedacted`. T010 `src/ai/audit.cpp` request id and raw stop reason bounded
(same value under 128 bytes); `provider_audit.cpp` was done earlier. T011 `qt::scrubFailureMessage` (redactSecrets
then the privacy redaction) in the Claude and compatible adapters; case `adapters`. T012 case `records`: failure
message, request id, stop reason and reply echoing planted values; every output file and the captured console 0
findings (the request ids are planted as bare tokens: the boundary scanner does not flag a token glued to a prefix such
as `req-ghp_...`; reported to the lead as a scanner observation, not changed here). T013 case `long`: 1 MB stored
<= 400 bytes, 0 findings, well under 2 s (time printed); 9 MB withheld whole with `failure_message_withheld: true` in
the wire record. T014: targeted tests 20/20 and the audit tests 22/22 passed.

## Phase 7: Convergence

- [x] T015 Record in quickstart.md that the mock fullsong takes no free-text input (fixed offline reference) and, in the `requests` case, register the planted values as session secrets for the fullsong run and assert none reaches its requests, per SC-001 (partial)
- [x] T016 Add the allow table (path findings only, each with a reason; the output folder name in console output) to tests/qt/test_real_validation_leaks.cpp and apply it to the `records` console scan, per FR-006 / SC-002 (partial)

Implement pass (2026-12-10): T015 quickstart note and the planted values registered as session secrets for the fullsong run; T016 allow table (path findings only, with reasons) applied to the console scan, with a self-check that a secret or another path is never accepted; test_real_validation_leaks passed.
