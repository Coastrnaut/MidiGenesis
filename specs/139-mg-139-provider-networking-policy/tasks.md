# Tasks: MG-139 Provider networking policy

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/netpolicy-api.md, quickstart.md
**Tests**: required (constitution §V): tests are written and seen failing before the module exists.

## Phase 1: Setup

- [x] T001 Create `.autonomy/evidence/MG-139/` for red-phase logs

## Phase 2: Foundational tests (red first)

- [x] T002 Write `tests/qt/test_netpolicy.cpp` (QtTest, globbed): (a) default `NetworkSettings` is Offline with empty allowlist; (b) endpoint table ≥ 12 cases from spec US1–US3 with expected `allowed` and reason code (`net.offline`, `net.local_only`, `net.bad_url`, `net.too_long`, `net.scheme`, `net.userinfo`, `net.not_allowlisted`, `net.port`, `net.private_address`, `net.ok_loopback`, `net.ok_allowlisted`); (c) case-insensitive host and trailing-dot match; lookalike hosts refused; (d) known Anthropic entry present but inactive; (e) QSettings save/load round trip and invalid stored values → Offline/empty; (f) offline zero-connection: a `QTcpServer` on 127.0.0.1 and an `OpenAiCompatibleProvider` pointed at it with default settings → response not ok with code `net.offline` and `hasPendingConnections()` false after 300 ms
- [x] T003 Update `tests/qt/test_llm_client.cpp`: existing fake-server tests set `cfg.network.mode = LocalOnly`; the loopback validator tests keep passing; add a test that a provider in Offline mode never connects; add a test that a fake loopback server answering `302 Location: http://127.0.0.1:<other>/` is not followed (error returned, second server sees no connection) per FR-007
- [x] T004 Extend `tests/gui/test_studio.cpp` `modelManagerNoNetworkAndGating`: default mode shown "Offline"; with endpoint set and mode Offline the local LLM gate reports networking is off; switching to Local only and back persists to settings
- [x] T005 Build and record the failing output to `.autonomy/evidence/MG-139/red-phase-build.log`

## Phase 3: User Story 1 - Offline by default (P1) MVP

- [x] T006 [US1] Implement `include/midigenesis/qt/netpolicy.h` + `src/qt/netpolicy.cpp`: `NetworkMode` (Offline default; persisted "offline"/"local"/"remote"), `AllowlistEntry` (host lower-case, no trailing dot, non-empty; port 1..65535 default 443; label; known), `NetworkSettings`, `PolicyDecision`, `evaluateEndpoint` (pure, no DNS, URL ≤ 2048 chars), `knownProviderEntries()` (api.anthropic.com:443 "Anthropic API (official)"), `loadNetworkSettings`/`saveNetworkSettings` (QSettings `network/mode`, `network/allowlist` JSON)
- [x] T007 [US1] Wire `include/midigenesis/qt/llm.h` / `src/qt/llm.cpp`: `LlmEndpointConfig::network` (default Offline); `complete()` evaluates the policy before creating any network object and returns the decision code on refusal; `validateLoopbackUrl` = LocalOnly evaluation; keep `ManualRedirectPolicy`

## Phase 4: User Story 2 - Local model on this machine (P1)

- [x] T008 [US2] Models panel (`src/gui/panels.{h,cpp}`): mode selector (accessible name "Network mode") persisted via QSettings; local LLM gate requires mode ≠ Offline and passes `network` settings into the endpoint config; status text explains when networking is off

## Phase 5: User Story 3 - Explicitly approved remote provider (P1)

- [x] T009 [US3] Models panel allowlist: list active entries; "Add Anthropic API" (known entry) and "Add host" (host + port, HTTPS only) and "Remove"; accessible names; persisted

## Phase 6: Polish

- [x] T010 Docs: `docs/security.md` (modes, allowlist, defaults, refusal codes), `docs/guides/engines.md` and `README.md` replace any "loopback only" statement
- [x] T011 Full Debug/Release/core CTest green; scope and baseline checks green; commit; gate MG-139; record ledger; push

## Dependencies

T001 → T002..T004 → T005 (red) → T006 → T007 → T008 → T009 → T010 → T011. T002–T004 edit different files and can be written in parallel.

## Implementation Strategy

MVP = US1 (policy module + offline guarantee). US2 keeps local LLM usable; US3 adds the remote allowlist.

## Phase 7: Convergence

- [x] T012 Add custom HTTPS host and port inputs with an "Add host" button (accessible names) to the Models panel in src/gui/panels.cpp and exercise them in tests/gui/test_studio.cpp per FR-011 (partial)
