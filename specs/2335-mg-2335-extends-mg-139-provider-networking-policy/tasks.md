# Tasks: Destination allowlist judged at send time, every tool round (MG-2335)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tool-time-policy.md

**Test regex (targeted run)**: `^(backlog\.r8_062\.ac01|test_mg2335_tool_time_allowlist|test_netpolicy|test_endpoint_policy|test_llm_client|test_provider_local|governance\.(interface_index|r6_test_honesty))$`

Tests are requested by the spec (AC-1 names `backlog.r8_062.ac01`), so each story has its test cases first. All test
cases live in one QtTest program; each story adds its own slots.

**Shared with MG-2334**: include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp, include/midigenesis/qt/llm.h,
src/qt/llm.cpp, src/qt/localserver.cpp. Touch only the
`liveNetwork` fields and the two policy calls named below; merge main first if MG-2334 has landed.

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2335-mg-2335-extends-mg-139-provider-networking-policy/RESUME.md

## Phase 2: Foundational

- [X] T002 Declare `using NetworkSettingsSource = std::function<std::optional<NetworkSettings>()>;` ("empty function = no live check (old route)"; "std::nullopt = unreadable → judged as NetworkSettings{} (offline, empty)"), `NetworkSettingsSource perUserNetworkSettingsSource(QString settingsFile = {});`, `PolicyDecision evaluateAtSendTime(const QString& url, const NetworkSettings& setup, const NetworkSettingsSource& live);` and the new field `bool toolTime = false;` on `PolicyDecision` with contract comments in include/midigenesis/qt/netpolicy.h
- [X] T003 Implement `evaluateAtSendTime` (decision rule of data-model.md: set-up first; no source → set-up; live once; nullopt → `NetworkSettings{}`; live refusal returns the live code with reason suffix " (network settings changed after the work started)" and `toolTime = true`; allowed → the set-up decision) and `perUserNetworkSettingsSource` (fresh QSettings per call, per-user default or the INI file, `loadNetworkSettings`; reads only `network/*`) in src/qt/netpolicy.cpp
- [X] T004 Add `NetworkSettingsSource liveNetwork;` to `GuardedHttpRequest` and `LlmEndpointConfig` in include/midigenesis/qt/llm.h and to `ClaudeConfig` in include/midigenesis/qt/claude.h (default empty)

## Phase 3: User Story 1 - turning networking off stops the next round (P1)

**Independent test**: slots `offlineBetweenRounds`, `allowlistRemovedBetweenRounds`, `portChangedBetweenRounds`, `profileRemovedBetweenRounds`, `unreadableLiveIsOffline` of `test_mg2335_tool_time_allowlist`

- [X] T005 [US1] Create tests/qt/test_mg2335_tool_time_allowlist.cpp with a QTcpServer stand-in on 127.0.0.1 that counts connections and answers an OpenAI-compatible tool-call reply, a scripted `ClientTool`, a planted `NetworkSettingsSource` whose value the test changes between rounds, and a planted resolver that records calls and returns an empty list; slots: offline switch after round 1 → `runToolLoop` failure `net.offline`, `providerCalls == 2` with the second refused before the transport, stand-in count 1; allowlist removal on `https://api.example.test` → round 1 `net.dns_failed` (resolver called once), next `net.not_allowlisted` with the resolver not called again and `transportCounters().networkObjects` unchanged; port change → `net.port`; profile removal under LocalOnly → `net.local_only`; source returning nullopt → `net.offline`; every refusal has `toolTime == true` and a reason ending in the suffix; the planted source counts its calls and the count equals the number of requests handed to the transport (FR-011); a set-up URL `https://user:pw@api.example.test` refused at tool time has no `user` or `pw` in its reason (FR-009); the allowlist case relies on the planted resolver (empty list) running before the MG-3774 live-call guard (llm.cpp:326-333), so no system lookup and no live call happen
- [X] T006 [US1] In src/qt/llm.cpp `guardedPostJson` (line 321) replace `evaluateEndpoint(r.url, r.network)` with `evaluateAtSendTime(r.url, r.network, r.liveNetwork)`; nothing else in the order changes (live-call guard, resolver, network object stay after it)
- [X] T007 [US1] Copy the source into the request: `hr.liveNetwork = cfg_.liveNetwork;` beside `hr.network` in src/qt/llm.cpp (`OpenAiCompatibleProvider::sendOnce`, line 611), src/qt/claude.cpp (`ClaudeMessagesProvider::send`, line 297), src/qt/claude_batch.cpp (`ClaudeBatchRoute::call`, line 114) and src/qt/localserver.cpp (model listing, line 68)
- [X] T008 [US1] Add `NetworkSettingsSource liveNetwork;` to `ProviderChainOptions` in include/midigenesis/qt/provider_factory.h and, in src/qt/provider_factory.cpp where the payload gate is applied (around line 306), copy it into `o.claude->liveNetwork` or `o.local->liveNetwork` when that config's source is empty; slot `chainOptionReachesTransport` in the test file
- [X] T009 [US1] Slot `noResendNoSwitch` in tests/qt/test_mg2335_tool_time_allowlist.cpp: after a tool-time refusal inside the MG-177 resilient chain, the stand-in count does not grow, the chain reports the policy failure kind (not retryable) and no other route is built

## Phase 4: User Story 2 - a wider live setting never widens a running session (P1)

**Independent test**: slots `widerLiveAdmitsNothing`, `bothAllowIsOldBehaviour`

- [X] T010 [P] [US2] Slots in tests/qt/test_mg2335_tool_time_allowlist.cpp: set-up refuses (`net.not_allowlisted`), live allowlists the host → refused with the set-up code, `toolTime == false`, resolver never called; both allow → decision equals `evaluateEndpoint(url, setup)` field by field

## Phase 5: User Story 3 - strict matching and redirect refusal in every round (P1)

**Independent test**: slots `redirectInRoundTwoEndsLoop`, `lookalikeTableAtToolTime`

- [X] T011 [US3] In src/qt/llm.cpp `judgeRedirect` (line 292) judge the target with `evaluateAtSendTime(target, r.network, r.liveNetwork)`; the target is never resolved or contacted
- [X] T012 [US3] Slot `redirectInRoundTwoEndsLoop`: the stand-in answers round 2 with `307 Location: http://127.0.0.1.evil.test/v1/chat/completions`; the loop ends with `net.redirect` naming `127.0.0.1.evil.test` and its decision code, stand-in count 2, no round 3, and the resolver is never asked for the target
- [X] T013 [P] [US3] Slot `lookalikeTableAtToolTime`: at least 10 rows (`api.example.test.evil.test`, `evil-api.example.test`, `api.example.test.` (allowed), `API.EXAMPLE.TEST` (allowed), `api.example.test:8443` (`net.port`), IDN look-alike `аpi.example.test` (`net.not_allowlisted`), `http://api.example.test` (`net.scheme`), `https://user:pw@api.example.test` (`net.userinfo`), `https://10.0.0.5` (`net.private_address`), `https://0x7f.0.0.1` (`net.noncanonical_address`)); verdict and code from `evaluateAtSendTime(url, setup, live)` with live = setup equal `evaluateEndpoint(url, setup)`

## Phase 6: Polish and cross-cutting

- [X] T014 Planted revert slot `revertIgnoresLive` in tests/qt/test_mg2335_tool_time_allowlist.cpp: replay the offline-switch case of T005 with the request judged by `evaluateEndpoint(url, setup)` alone (the MG-139 behaviour) and assert that round 2 would be admitted, so the tool-time case of T005 is shown to depend on the live check (SC-005)
- [X] T015 Register the alias in tests/qt/CMakeLists.txt next to `backlog.r8_048.ac01`: `add_test(NAME backlog.r8_062.ac01 COMMAND mg_qt_tests test_mg2335_tool_time_allowlist)` with the same TIMEOUT 300 and offscreen ENVIRONMENT; add a comment "MG-2335 (R8-062, extends MG-139)"; re-run `cmake --preset windows-msvc-ninja`
- [X] T016 If the gate's core filter drops the new tests, add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted); run `governance.interface_index` (no new interface expected) and `governance.r6_test_honesty`
- [X] T017 Run the targeted regex above through the test token; confirm the existing networking tests pass unchanged (SC-004); tick tasks and update RESUME.md

## Dependencies

- T002 → T003 → T004 → (US1, US2, US3). T006 before T005's slots can pass; T011 before T012.
- US2 and US3 depend only on Phase 2 and T006; they can follow US1 in any order.

## Parallel examples

- After T006: T010 and T013 (different slots of one file; coordinate as one editor) while T007/T008 change adapters.

## Implementation strategy

MVP = Phases 2-3 (live check in the transport and wiring); then US2 and US3 slots; then the alias and governance.
The GUI wiring of `perUserNetworkSettingsSource()` is a GUI split (plan §Splits), not a task here.

## Phase 7: Convergence

- [x] T018 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: test_studio_chain_live_network no. 2117 Passed, slot retryOfTheLocalConnectionStopsAtOffline; amendments/001.md point 2) Give the studio's local model listing (src/gui/ai_connection_wiring.cpp:105-108, `listCompatibleModels`) the person's live settings source, or record in an amendment that this loopback check keeps fixed settings, and test it, per FR-003 (partial)
- [x] T019 (the same log, test_studio_chain_live_network no. 2117 Passed, slots offlineDuringTheNameLookup, runningCallStoppedByOffline and runningListingStoppedByOffline; amendments/001.md point 1) Record in an amendment that MG-4227 reads the live settings again after the name lookup (src/qt/llm.cpp:381) and while the call runs (src/qt/llm.cpp:222), replacing FR-011's "read once per request", and add a test of that read order, per FR-011 (contradicts)
