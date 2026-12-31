# Tasks: No proxy bypass, local reading of the sentence, budgeted role calls (MG-1365)

**Input**: spec.md, plan.md, data-model.md, contracts/egress-and-budget.md, research.md
**Tests**: requested (ledger names, planted faults).

**CTest regex**: `^backlog\.cap_0079\.|^core\.proof_e_flow$|^core\.final_turn$|^backlog\.cap_0072\.|^provider\.redirect_relay_all_paths$`

**Planted faults**:
- PF-1 honouring the proxy variable: the line that sets NoProxy for direct requests in `guardedPostJson` taken out; the transport then reports that its connection was not set to use no proxy, and ac01 fails. (The stand-in proxy cannot count a connection here: Qt itself never asks a proxy for a loopback address.)
- PF-2 following redirects: existing fixture (`test_redirect_allowlist`); still refused.
- PF-3 free text sent with no log entry: a `PreparedSend` built without `localShare`; `sendBrief` must refuse `proof_e.no_local_read` with 0 sends.
- PF-3b the line not written: the `appendEvent` of the line in `sendBrief` taken out; `ac02_process_free_text_locally_before_clo` and `ac02_window` fail (0 lines).
- PF-5 a cut-off tool call runs: the `tool.arguments_truncated` refusal in `src/ai/provider/toolloop.cpp` taken out; ac03 fails (the change of the cut-off call is staged and a third request is booked).
- PF-4 max-tokens step skipped: the budget parameter read but not passed to `ToolLoopOptions`; ac03 sees a request limit above the remaining budget.

## Phase 1: Setup

- T001 ~~Read `include/midigenesis/qt/netpolicy.h:23-60`, `src/qt/netpolicy.cpp:190-215`, `src/qt/llm.cpp:200-213,310-350`, `include/midigenesis/qt/llm.h:59-95`, `include/midigenesis/ai/audit.h:91-130`, `src/orchestration/sentence_song.cpp:150-185`, `include/midigenesis/ai/brief.h:94-135`, `src/mcp/studio/studio_roles.cpp:170-250`, `tests/qt/test_redirect_allowlist.cpp`, `tests/core/test_proof_e_flow.cpp` and `tests/ai/scope/content_scope_check.cpp` to confirm plan.md references, and find where the Claude and compatible adapters build `StructuredResponse` from `GuardedHttpResult`.~~ Struck 2026-12-28: a reading step that no log can prove, done by the work that followed (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861).

## Phase 2: Foundational

(none: the three stories touch disjoint files)

## Phase 3: User Story 1 - no proxy bypass (P1)

- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/qt/test_local_compatible.cpp:825-885; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1511 and 1580 Passed) Add case `proxyVariablesAreIgnoredForThisComputer` to `tests/qt/test_local_compatible.cpp`: HTTPS_PROXY and HTTP_PROXY (upper and lower case) name a stand-in proxy on 127.0.0.1; a chat request and a model list for a server on 127.0.0.1 give the proxy 0 connections, and the transport reports a connection without a proxy (`GuardedHttpResult::withoutProxy`), while a plain client does reach the stand-in for a LAN address (SC-001). PF-1 makes it fail
- T003, T004, T005: withdrawn 2026-12-24 (lead ruling for research R161). They described a per-provider proxy option that was never built; it is parked for the owner (FR-001)
- [x] T006 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: registered in tests/qt/CMakeLists.txt:53-55 with the three cases; backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas green in gate 14, MG-1807 run 20261228T230637Z) [US1] `backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas` in `tests/qt/CMakeLists.txt` runs `lanServerNeverUsesAProxy`, `loopbackPostNeverUsesAProxy` and `proxyVariablesAreIgnoredForThisComputer`

## Phase 4: User Story 2 - local reading first (P2)

- [x] T007 [P] [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 704 Passed) `tests/core_standalone/local_share_check.cpp`: the sentence "funk at 104 bpm in E minor with a slap bass" through a scripted interpreter writes one `mg.local_share/1` line with explicit_fields, total_fields (= `briefFields().size()`), sentence_chars and share, before the send; a sentence with nothing readable gives share 0; PF-3.
- [x] T008 [US2] In `src/orchestration/sentence_song.cpp` `prepareBrief`, call `br::localBrief(sentence)` first and fill `PreparedSend::localShare` (new optional member in the header of sentence_song); `localBrief` errors (other than `brief.sentence`) give share 0, not a refusal.
- [x] T009 [US2] In `sendBrief`, refuse `proof_e.no_local_read` when `localShare` is absent; write the `mg.local_share/1` line (counts only, "No words") beside the run's send records before `sendOnce`.
- [x] T010 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: registered in tests/core/CMakeLists.txt:2993-2997; backlog.cap_0079.ac02_process_free_text_locally_before_clo green in gate 14, MG-1807 run 20261228T230637Z) [US2] Register `backlog.cap_0079.ac02_process_free_text_locally_before_clo` (`mg_core_tests local_share_check`) in `tests/core/CMakeLists.txt` next to `core.proof_e_flow`.
- [x] T016 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: tests/gui/test_proof_e_gui.cpp:448; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 2164 Passed) Case `localReadingIsLoggedBeforeTheBriefSend` in `tests/gui/test_proof_e_gui.cpp`, registered as `backlog.cap_0079.ac02_window` in `tests/qt/CMakeLists.txt`: in the studio window the preview writes nothing; Send once writes one `mg.local_share/1` line, older than the record of the send, with counts and no words; PF-3, PF-3b

## Phase 5: User Story 3 - budgeted role calls (P2)

- [x] T011 [P] [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: roles_check.cpp:513-603, limits 256, 200, 100 and the cut-off call; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 4547 Passed) Extend mode `output_budget` of `tests/cli/studio/roles/roles_check.cpp`: every request's limit read from the budget session (budget 400 gives 256, 200, 100), tools withheld below the minimum, a cut-off tool call never runs (PF-5), and without the option or with 0 the booked requests are the same; PF-4
- [x] T012 [US3] In `src/mcp/studio/studio_roles.cpp` read `output_budget` ("0 or 1..65536", refusal `studio.usage.output_budget`) and `min_tool_tokens` ("1..65536, default 128") and set `opts.outputBudgetTokens` / `opts.minToolCallTokens` only when the budget is non-zero.
- [x] T013 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: registered in roles.cmake:12-14; backlog.cap_0079.ac03_set_role_call_token_limit_budget green in gate 14, MG-1807 run 20261228T230637Z) [US3] `backlog.cap_0079.ac03_set_role_call_token_limit_budget` in `tests/cli/studio/roles/roles.cmake` runs that mode

## Phase 6: Polish

- [ ] T014 Build through the build token (Qt transport and core); run the regex through the test token; enable each planted fault once.
- [x] T015 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; core.proof_e_flow, governance.qt_free_core, build.qt_free_core_guard and build.core_only green in gate 14, MG-1807 run 20261228T230637Z) Confirm proof E fixtures replay unchanged, and mg_core links no Qt.

## Dependencies

T001 → US1 (T002-T006), US2 (T007-T010, T016), US3 (T011-T013) in any order → T014 → T015.

## Parallel

T007 and T011 [P] alongside US1.

## Strategy

MVP: US1. 13 tasks (US1 2, US2 5, US3 3; three withdrawn). About 3 h.
