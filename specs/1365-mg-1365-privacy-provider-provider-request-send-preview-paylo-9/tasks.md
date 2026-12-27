# Tasks: No proxy bypass, local reading of the sentence, budgeted role calls (MG-1365)

**Input**: spec.md, plan.md, data-model.md, contracts/egress-and-budget.md, research.md
**Tests**: requested (ledger names, planted faults).

**CTest regex**: `^backlog\.cap_0079\.|^core\.proof_e_flow$|^core\.final_turn$|^backlog\.cap_0072\.|^provider\.redirect_relay_all_paths$`

**Planted faults**:
- PF-1 honouring the proxy variable: the old `nam.setProxy` rule (NoProxy for loopback only) restored by a test switch; the fake proxy on 127.0.0.1 counts 1 connection and ac01 fails.
- PF-2 following redirects: existing fixture (`test_redirect_allowlist`); still refused.
- PF-3 free text sent with no log entry: a `PreparedSend` built without `localShare`; `sendBrief` must refuse `proof_e.no_local_read` with 0 sends.
- PF-4 max-tokens step skipped: the budget parameter read but not passed to `ToolLoopOptions`; ac03 sees a request limit above the remaining budget.

## Phase 1: Setup

- [ ] T001 Read `include/midigenesis/qt/netpolicy.h:23-60`, `src/qt/netpolicy.cpp:190-215`, `src/qt/llm.cpp:200-213,310-350`, `include/midigenesis/qt/llm.h:59-95`, `include/midigenesis/ai/audit.h:91-130`, `src/orchestration/sentence_song.cpp:150-185`, `include/midigenesis/ai/brief.h:94-135`, `src/mcp/studio/studio_roles.cpp:170-250`, `tests/qt/test_redirect_allowlist.cpp`, `tests/core/test_proof_e_flow.cpp` and `tests/ai/scope/content_scope_check.cpp` to confirm plan.md references, and find where the Claude and compatible adapters build `StructuredResponse` from `GuardedHttpResult`.

## Phase 2: Foundational

(none: the three stories touch disjoint files)

## Phase 3: User Story 1 - no proxy bypass (P1)

- [ ] T002 [US1] Add case `proxyVariableIgnored` to `tests/qt/test_redirect_allowlist.cpp`: (a) the pure `proxyChoice(const PolicyDecision&)` on planted decisions: `net.ok_allowlisted` without the option -> NoProxy, with it -> system proxy, `net.ok_loopback` -> NoProxy either way; (b) end to end on loopback: HTTPS_PROXY/HTTP_PROXY set to a fake proxy on 127.0.0.1 for the test process only, a fake provider on 127.0.0.1 -> the proxy counts 0 connections; PF-1 (the old rule restored) makes (a) fail for `net.ok_allowlisted`. A real remote TLS endpoint is not used (no certificates in the fixtures).
- [ ] T003 [US1] Add `bool useSystemProxy = false;` to `AllowlistEntry` and `PolicyDecision` in `include/midigenesis/qt/netpolicy.h`; save `"use_system_proxy"` only when true and read a missing key as false in `src/qt/netpolicy.cpp`; set `PolicyDecision.useSystemProxy` from the admitted entry.
- [ ] T004 [US1] Add `proxyChoice(const PolicyDecision&)` to `include/midigenesis/qt/llm.h` / `src/qt/llm.cpp` and use it in `guardedPostJson` in place of the rule at llm.cpp:348: `NoProxy` unless `decision.useSystemProxy` (loopback always `NoProxy`); set `GuardedHttpResult::viaSystemProxy` (new, `include/midigenesis/qt/llm.h`).
- [ ] T005 [US1] Add `bool viaSystemProxy = false;` to `StructuredResponse` (`include/midigenesis/ai/provider.h`, "never serialised to a provider") and copy it in the adapters found in T001; `AuditRecord` (`include/midigenesis/ai/audit.h`) writes `"via_system_proxy": true` only when set.
- [ ] T006 [US1] Register `backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas` (`mg_qt_tests test_redirect_allowlist proxyVariableIgnored`) in `tests/qt/CMakeLists.txt` with the ENVIRONMENT of lines 681-683.

## Phase 4: User Story 2 - local reading first (P2)

- [ ] T007 [P] [US2] Add case `local_share` to `tests/core/test_proof_e_flow.cpp`: the sentence "funk at 104 bpm in E minor with a slap bass" through a scripted interpreter writes one `mg.local_share/1` line with explicit_fields, total_fields (= `briefFields().size()`), sentence_chars and share, before the send; a sentence with nothing readable gives share 0; PF-3.
- [x] T008 [US2] In `src/orchestration/sentence_song.cpp` `prepareBrief`, call `br::localBrief(sentence)` first and fill `PreparedSend::localShare` (new optional member in the header of sentence_song); `localBrief` errors (other than `brief.sentence`) give share 0, not a refusal.
- [x] T009 [US2] In `sendBrief`, refuse `proof_e.no_local_read` when `localShare` is absent; write the `mg.local_share/1` line (counts only, "No words") beside the run's send records before `sendOnce`.
- [ ] T010 [US2] Register `backlog.cap_0079.ac02_process_free_text_locally_before_clo` (`mg_core_tests proof_e_flow_check` with the fixture dir and the case name) in `tests/core/CMakeLists.txt` next to `core.proof_e_flow`.

## Phase 5: User Story 3 - budgeted role calls (P2)

- [ ] T011 [P] [US3] Add case `role_output_budget` to `tests/ai/scope/content_scope_check.cpp`: role run with `output_budget` 600 and `min_tool_tokens` 200 against a recording scripted provider reporting usage; every request's maxTokens <= what is left; tools withheld once less than 200 is left; no truncated tool call runs; without the parameter the recorded requests equal today's bytes; PF-4.
- [x] T012 [US3] In `src/mcp/studio/studio_roles.cpp` read `output_budget` ("0 or 1..65536", refusal `studio.usage.output_budget`) and `min_tool_tokens` ("1..65536, default 128") and set `opts.outputBudgetTokens` / `opts.minToolCallTokens` only when the budget is non-zero.
- [ ] T013 [US3] Register `backlog.cap_0079.ac03_set_role_call_token_limit_budget` running the T011 case, next to the existing registration of `content_scope_check` in `tests/ai/scope/scope.cmake:4-5`.

## Phase 6: Polish

- [ ] T014 Build through the build token (Qt transport and core); run the regex through the test token; enable each planted fault once.
- [ ] T015 Confirm settings files written before this feature load with the option off, proof E fixtures replay unchanged, and mg_core links no Qt.

## Dependencies

T001 → US1 (T002-T006), US2 (T007-T010), US3 (T011-T013) in any order → T014 → T015.

## Parallel

T007 and T011 [P] alongside US1.

## Strategy

MVP: US1. 15 tasks (US1 5, US2 4, US3 3). About 3 h; GUI checkbox is a split for the studio window slot.
