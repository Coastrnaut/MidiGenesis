# Tasks: Outbound request guards (MG-1364)

**Input**: spec.md, plan.md, data-model.md, contracts/outbound-guards.md, research.md
**Tests**: requested (ledger names, planted faults).

**CTest regex**: `^backlog\.cap_0078\.|^core\.api_verb_route$|^core\.failover_policy_standalone$`

Test names (ledger): `backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency`,
`.ac02_check_provider_payload_against_paylo`, `.ac03_redact_cap_tool_result_sent_provider`,
`.ac04_redact_personal_term_brief_keeping_i`, `.ac05_refuse_alternate_account_provider_fa`,
`.ac06_refuse_relaying_host_side_channel`.

**Planted faults**:
- PF-1 resend without key or status check: a test hook that skips the key comparison; expected the ac01 test fails (a request is sent).
- PF-2 audit passing an extra field: a request with `reasoning` set for a role whose declaration omits it; with the audit removed the ac02 test fails.
- PF-3 raw tool result: `sanitizeRequest` bypassed for tool results; ac03 sees the planted path. Planted `listen(` on any address in a fixture source file; the scan flags it.
- PF-4 redaction removing a mood word: a personal-term list containing "sad"; intentConflicts must be 1 and the preview count non-zero.
- PF-5 alternate account: a planted decision that allows an account switch for 500; ac05 fails.
- PF-6 any HTTPS base URL accepted: covered by the existing relay fixture of `test_redirect_allowlist`.

## Phase 1: Setup

- [x] T001 (independent reader: yes, as overtaken, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: a read) Read `src/ai/api_verb_route.cpp:100-120,236-262`, `include/midigenesis/ai/api_verb_route.h:73-115`, `include/midigenesis/ai/privacy.h:19-104`, `src/ai/consent/privacy.cpp`, `include/midigenesis/ai/failover_policy.h`, `include/midigenesis/orchestration/role.h:24-40` and `tests/qt/CMakeLists.txt:680-683` to confirm plan.md references.

## Phase 2: Foundational

- [ ] T002 Create `include/midigenesis/ai/payload_policy.h` and `src/ai/consent/payload_policy.cpp`: `PayloadField` "system | turns | tools | output_schema | max_tokens | reasoning | grammar", `PayloadDeclaration`, `PayloadAudit`, `defaultPayloadDeclaration()` (all fields), `declaredPayloadFor(role)` (default for every role in `builtinRoleProfiles()` and for an empty role), `auditPayload`.

## Phase 3: User Story 1 - keyed resend (P1) [split MG-1364a]

- [x] T003 [US1] Add mode `keyed_resend` to `tests/ai/budget/api_verb_route_check.cpp`: an open line with key -> resend sends 1 request and writes `resend` + new open line with `resend_of`; same key again -> `route.api.resend_used`, 0 sends; no key -> `route.api.resend_no_key`; closed call -> `route.api.resend_not_uncertain`; old open line without `resend_key` -> `route.api.resend_no_key`; resend without consent -> the existing consent refusal; PF-1. (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0078.ac01 passed after a test fix; plant PF1 red)
- [x] T004 [US1] In `src/ai/api_verb_route.cpp` write `resend_key` ("32 lower-case hex, optional") on the open line before the send; record `resend_of` when set. (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0078.ac01 and core.api_verb_route passed)
- [x] T005 [US1] Add `ApiVerbRoute::resend` (`include/midigenesis/ai/api_verb_route.h`, `src/ai/api_verb_route.cpp`): check via `openCalls`, refuse per contract, append the `resend` line durably (`platform::appendDurable`) before calling the existing send path, which applies consent, cap and reservation. (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0078.ac01 passed; plant PF1 red; resend takes the song content too)
- [x] T006 [US1] Register `backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency` (`mg_core_tests api_verb_route_check keyed_resend`) in `tests/core/CMakeLists.txt` next to `core.api_verb_route`. (slot-6 145e9d7be1, 2026-12-24: registered and run, passed)

## Phase 4: User Story 2 - payload audit, tool results, loopback (P1) [split MG-1364b]

- [ ] T007 [US2] Create `tests/ai/privacy/payload_guard_check.cpp` with modes `payload` (PF-2; declared-only request passes; every builtin role with its default passes), `tool_result` (path, e-mail, key-like string replaced, length within `PrivacyPolicy::maxTurnChars` (privacy.h:23); PF-3) and `loopback` (walks `${PROJECT_SOURCE_DIR}/src`, which holds no holdout data, for `listen(` calls; a planted fixture file passed as the second argument must be flagged).
- [ ] T008 [US2] Call `auditPayload(req, declaredPayloadFor(req.role))` in `PrivacyFilteredProvider::send` (`src/ai/consent/privacy.cpp`) after `sanitizeRequest`; refuse `privacy.payload_undeclared` before `inner_.send`. Scope: every chain built by the provider factory (`src/qt/provider_factory.cpp:418`); routes that build their own chain without it (for example `ApiVerbRoute`, which takes a ready provider) are covered only when given a factory chain, and are listed as a follow-up otherwise.
- [ ] T009 [US2] Register `backlog.cap_0078.ac02_check_provider_payload_against_paylo` and `backlog.cap_0078.ac03_redact_cap_tool_result_sent_provider` (both `mg_core_tests payload_guard_check ...`) in `tests/core/CMakeLists.txt`.

## Phase 5: User Story 3 - brief words, account, relay (P2) [split MG-1364c]

- [x] T010 [US3] Create `include/midigenesis/ai/intent_words.h` and `src/ai/consent/intent_words.cpp` (fixed list; `intentConflicts`); add `intentConflicts` to `RedactionReport` in `include/midigenesis/ai/privacy.h` ("excluded from total()") and fill it in `redactText`. (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0078.ac04 passed; plant PF4 red)
- [x] T011 [US3] Add mode `brief` to `tests/ai/privacy/payload_guard_check.cpp`: the planted brief keeps every tempo and mood word and loses "Maria" and "Leeds"; PF-4 gives intentConflicts 1. (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0078.ac04 passed; plant PF4 red)
- [x] T012 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: failover_policy_check.cpp:27-42; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 941 and 942 Passed) Add a case to `tests/core_standalone/failover_policy_check.cpp`: 429, 402, 529, 500 with `keyFileAccountActive` true give `accountSwitchAllowed` false; 401/403 give KeyFailover; PF-5.
- [x] T013 [US3] Register `backlog.cap_0078.ac04_redact_personal_term_brief_keeping_i`, `backlog.cap_0078.ac05_refuse_alternate_account_provider_fa` (`tests/core/CMakeLists.txt`, `tests/workspace/CMakeLists.txt`) and `backlog.cap_0078.ac06_refuse_relaying_host_side_channel` as a second name for `mg_qt_tests test_redirect_allowlist` in `tests/qt/CMakeLists.txt` with the same ENVIRONMENT as lines 681-683. (slot-6 145e9d7be1, 2026-12-24: ac04, ac05 and ac06 registered and run, passed; ac04 in tests/core/CMakeLists.txt)

## Phase 6: Polish

- [ ] T014 Build through the build token; run the regex through the test token; enable each planted fault once and see its test fail.
- [ ] T015 Confirm calls.jsonl lines written before this feature still read and refuse resend; no metric rows; no src/gui change; mg_core links no Qt.

## Dependencies

T001 → T002 → US2. US1 (T003-T006) needs only T001. US3 needs T001. Each split is independent: 1364a = T003-T006, 1364b = T002, T007-T009, 1364c = T010-T013.

## Parallel

T003, T007 and T010 are in different files.

## Strategy

MVP: US1 (MG-1364a). 15 tasks: US1 4, US2 3, US3 4, shared 4.

## Phase 7: Convergence

- [ ] T016 Create the per-role payload declaration and `auditPayload`, and refuse `privacy.payload_undeclared` in PrivacyFilteredProvider::send (src/ai/consent/privacy.cpp:440) before the inner send, per FR-002/SC-002 (missing)
- [ ] T017 Register backlog.cap_0078.ac02_check_provider_payload_against_paylo with a planted undeclared field that must be caught, per FR-002/SC-002 (missing)
- [ ] T018 Add the `loopback` mode to tests/ai/privacy/payload_guard_check.cpp (scan src/ for listen( on a non-loopback address, planted fixture flagged) and register it, per FR-003 (partial)
- [ ] T019 Give the person a way to resend an uncertain call through ApiVerbRoute::resend from the studio (or CLI), with a gate test from that entry point, per FR-001/SC-001 (missing)

## Gate 4c review (2026-12-25)

- T001, T002, T007-T009, T012, T014-T019 stay open: converge.md lists 5 gaps (no payload declaration or auditPayload, no loopback guard, ac02 not registered, resend not reachable from the product).

**AC-3 is split out to MG-4821 (lead, 2026-12-25)**: the warning about a local model server that is open to the network needs
an observation of its listening address on each platform and a consent question at every place that contacts it. Until then no
warning text promises that question: the clause is taken out of the four messages (new wording on the owner's list).
