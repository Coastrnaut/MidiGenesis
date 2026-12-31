# Tasks: Offline silence, no timing text, key-check audit, egress events (MG-1367)

**Input**: spec.md, plan.md, data-model.md, contracts/mg1367-contracts.md, research.md
**Tests**: requested (ledger names, planted faults). User Story 4 (AC-4) moved to MG-4764 (lead decision 2026-12-25).

**CTest regex**: `^backlog\.cap_0081\.|^ai\.call_identity$|^governance\.network_census$`

**Planted faults**:
- PF-1 capturing only during generation: the offline walk with one test-only guarded request in the "save" state; ac01 must fail naming "save".
- PF-2 remaining budget appended to system prompt: a planted builder appends "remaining budget: 900 tokens"; ac02 must report it at `system`.
- PF-3 record step skipped: the `recordKeyCheck` call taken out of `AiAccountService::testKey` (a patch, no test switch in the product); ac03 must fail (0 entries after a refused key).
- PF-4 (moved to MG-4764) polling-based check with gaps: a test-only recorder that samples the counter every 50 ms instead of recording at open; the 5 ms connection is missed and ac04 must fail.
- PF-5 (AC-5, existing): MG-1228's planted checks in `call_identity_check`.

## Phase 1: Setup

- T001 ~~Read `include/midigenesis/qt/transport_counters.h`, `src/qt/transport_counters.cpp`, `src/qt/llm.cpp:300-430`, `include/midigenesis/qt/llm.h:59-95`, `include/midigenesis/qt/ai_account.h`, `src/qt/ai_account.cpp:44-56`, `include/midigenesis/qt/auditstore.h`, `tests/gui/test_provider_studio.cpp:60-160`, `tests/support/mock_http_server.h` and `tests/privacy_provider_r7.cmake` to confirm the plan's references.~~ Struck 2026-12-28: a reading step that no log can prove; the outside reader asks to strike it with a note, as for MG-1365 T001 (`closeout/box-verdicts-g14.md`, third batch, read at b8af58b861).

## Phase 2: Foundational

- T002 moved to MG-4764: create `include/midigenesis/ai/egress_events.h` and `src/ai/consent/egress_events.cpp` (mg_core, no Qt): `EgressEvent{seq, utc, kind, destination, purpose, code, durationMs}` and thread-safe `EgressEventLog` (capacity 1000, "when full, the oldest is dropped and `dropped` counts it"; seq ">= 1, gap-free per process"; destination "host:port", "no user info, path or query"; purpose "1..32 printable chars, default \"unspecified\"").
- [x] T003 [P] Create `include/midigenesis/ai/timing_terms.h` and `src/ai/consent/timing_terms.cpp` (mg_core): `findTimingTerms(const StructuredRequest&)` → `TimingMatch{word, place, offset}`, whole words elapsed|remaining|allowance, case-insensitive, over system, each turn's text and each tool result.

## Phase 3: User Story 1 - offline silence in every state (P1)

- [x] T004 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, eight states, counters after each, no QNetworkAccessManager child, PF-1 inline in aRequestOutsideGenerationIsNamed; test_mg1367_offline_states Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] Write `tests/gui/test_mg1367_offline_states.cpp` (QtTest, offscreen, `opts()` as in `tests/gui/test_provider_studio.cpp:62`): before the window, read `transportCounters()`; walk start screen, decline the AI offer, offline generation, a note edit, save, reopen, MIDI export, close; after each state compare; fail naming the state; assert no `QNetworkAccessManager` child. The same test then repeats the walk with PF-1 (one test-only guarded request in "save") and passes only when that walk fails naming "save".
- [x] T005 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, tests/qt/CMakeLists.txt 726-729, offscreen, TIMEOUT 300; Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] Register `backlog.cap_0081.ac01_capture_network_traffic_during_offli` in `tests/qt/CMakeLists.txt` with `QT_QPA_PLATFORM=offscreen` and TIMEOUT 300.

## Phase 4: User Story 2 - no timing text (P1)

- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/ai/privacy/mg1367_timing_terms_check.cpp, the sentence brief at :86-96; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6391, 6392 Passed) Write `tests/ai/privacy/mg1367_timing_terms_check.cpp` (Qt-free): record the requests of `llmPlanRequest` (`src/orchestration/llm_song_plan.cpp`), the long plan outline (`src/orchestration/long_plan.cpp:100`) and `prepareBrief`/`sendBrief` (`src/orchestration/sentence_song.cpp:155-185`) through an `ai::ScriptedModelProvider`; 0 matches; PF-2 reported at `system`; whole-word rule (an identifier-like "remainingMicros" in a tool name is not matched).
- [x] T007 [US2] Register `backlog.cap_0081.ac02_keep_timing_allowance_out_request` in `tests/privacy_provider_r7.cmake` (mg_core_tests, PASS "mg1367_timing_terms_check: OK", TIMEOUT 300).

- [x] T021 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, mg1367_timing_terms_check.cpp scans the catalogue, plan prompts, other builders, tool-loop requests and a planted tool description; core.mg1367_role_tools_timing Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Scan the offered tools too (`findTimingTerms`), the prompt catalogue, the other request builders and every request of a tool loop; a planted tool description is caught; `core.mg1367_role_tools_timing` scans the tools of every role

## Phase 5: User Story 3 - key-check audit (P2)

- [x] T008 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, include/midigenesis/qt/ai_account.h 28, 34-41, 62-68) [US3] Add `int httpStatus = 0;` ("0 = unknown") to `KeyTestResult` and `KeyCheckEntry{utc, providerKind, code, httpStatus, saved}`, `keyCheckEntries()` (bounded 100), `setKeyCheckAudit(std::shared_ptr<AuditStore>, bool encrypt)` to `include/midigenesis/qt/ai_account.h`.
- [x] T009 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: met in substance, src/qt/ai_account.cpp 46-48 and 64-83; note: the session name carries milliseconds, `key-check-yyyyMMddTHHmmsszzzZ`, not the `<yyyymmddThhmmssZ>` written below) [US3] In `src/qt/ai_account.cpp` record one entry on every return of `testKey` (key.missing, key.invalid_format, key.no_tester, the tester's result); with a store and retention > 0 save `SessionAudit` "key-check-<yyyymmddThhmmssZ>" with one `AuditRecord` (provider "claude", providerKind "claude", failureCode, failureStatus); never the key.
- [x] T010 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/qt/test_mg1367_key_check_audit.cpp:53-120; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1515 and 1581 Passed; note: the planted fault PF-3 belongs to T019) Write `tests/qt/test_mg1367_key_check_audit.cpp`: scripted tester returning key.invalid/401, key.valid, and a missing key; one entry each; retention 0 gives saved=false and no file; the key's text appears 0 times in the saved file bytes and entries; PF-3.
- [x] T011 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, src/gui/ai_connection.cpp 931) [US3] In `src/gui/ai_connection.cpp` (`keyTester`) set `httpStatus` from the connect error
- [ ] T011b [US3] Waits for the owner: save the entries in the studio (an audit store and its retention) and the page's sentence that an entry was not saved
- [x] T012 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, tests/qt/CMakeLists.txt 57-58; Passed in gate 14, MG-1807 run 20261228T230637Z) [US3] Register `backlog.cap_0081.ac03_record_consent_entry_failed_key_chec` in `tests/qt/CMakeLists.txt`.

## Phase 6: User Story 4 - egress events (moved to MG-4764)

MG-4764 builds these on the per-call log of MG-1228, so that there is one log. The lines are its starting point, not work here.

- T013 moved to MG-4764: In `src/qt/transport_counters.cpp` hold the process-wide `EgressEventLog`; add `egressEvents()` to `include/midigenesis/qt/transport_counters.h`.
- T014 moved to MG-4764: Add `std::string purpose = "unspecified";` to `GuardedHttpRequest` (`include/midigenesis/qt/llm.h`); in `src/qt/llm.cpp` record `open` right after `detail::countNetworkObject()` and `end` (code, steady-clock duration) on the plain GET return and the final return; destination from `out.decision.url` host and port only.
- T015 moved to MG-4764: Write `tests/qt/test_mg1367_egress_loopback.cpp` with `tests/support/mock_http_server.h`: 5 loopback requests (one answering at once, its end event present with duration_ms <= 5) give 5 open + 5 end events, seq gap-free and equal to the network-object delta; a policy-refused request gives 0 events; PF-4.
- T016 moved to MG-4764: Write `tests/ai/privacy/mg1367_egress_events_check.cpp` (Qt-free): bound 1000, drop-oldest with `dropped`, destination stripping of user info/path/query, purpose length rule.
- T017 moved to MG-4764: Register `backlog.cap_0081.ac04_record_egress_connection_event` (Qt test) and the Qt-free check in `tests/privacy_provider_r7.cmake`.

## Phase 7: User Story 5 - call record (P3, existing)

- [x] T018 [P] [US5] Register `backlog.cap_0081.ac05_record_sampling_parameter_local_runt` as a second name for `mg_core_tests call_identity_check` (PASS "call_identity_check: OK", work dir `${CMAKE_CURRENT_BINARY_DIR}/ai_call_identity_cap0081`) in `tests/ai/identity/identity.cmake`. No code change.

## Phase 8: Polish

- [ ] T019 Build through the build token; run the regex through the test token; enable each planted fault once.
- [x] T020 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET; in gate 14, MG-1807 run 20261228T230637Z, governance.network_census, governance.qt_free_core, build.qt_free_core_guard, build.core_only, ai.call_identity and backlog.cap_0081.ac05 Passed; no metric row added) Run `governance.network_census` (no new network object); confirm mg_core links no Qt; no metric rows; stored audits and call-identity logs read unchanged.

## Dependencies

T001 → T003 → US2; US1 and US3 independent → T019 → T020. MG-4764 (US4) needs MG-1228; nothing here waits for it.

## Parallel

T003 ‖ T008; T018 any time; US1, US2 and US3 in parallel.

## Strategy

MVP: US1. 16 tasks: setup 1, foundational 1, US1 2, US2 3, US3 6, US5 1, polish 2. Six more (T002, T013-T017) moved to MG-4764.
