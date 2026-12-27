# Outside converge: MG-2335 (destination allowlist judged at send time, every tool round)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (2)
The send-time check is built in the guarded transport and is supplied from the studio windows (wired by MG-4227), and backlog.r8_062.ac01 passes in the gate with the planted tool loop, redirect and look-alike cases. The studio's local model listing never gets a live source, and the code now reads the live settings more than once per request (MG-4227), unlike FR-011's text.

Product path used below ("studio chain"): studio composer session `setProviderSupplier` src/gui/mainwindow.cpp:612 -> :618 `o.liveNetwork = perUserNetworkSettingsSource(...)` (also Plan with Claude and compose :2272, :2355, provider check src/gui/provider_studio.cpp:1302, panels.cpp:1022, ai_connection.cpp:318) -> `ProviderFactory::build` src/qt/provider_factory.cpp:277 -> :340-342 copies it into the Claude/compatible config -> adapter src/qt/claude.cpp:298 / src/qt/llm.cpp:696 `hr.liveNetwork` -> `guardedPostJson` src/qt/llm.cpp:359 -> `evaluateAtSendTime` src/qt/netpolicy.cpp:319.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | studio chain; both decisions at netpolicy.cpp:320-325 | backlog.r8_062.ac01 (tier_gate, Passed) = test_mg2335_tool_time_allowlist (tier_gate, Passed); tests/qt/test_mg2335_tool_time_allowlist.cpp:138, :274 | none | none |
| FR-002 | studio chain -> netpolicy.cpp:325-328 (live code, suffix, `toolTime`); refused before lookup llm.cpp:360 | backlog.r8_062.ac01 (Passed); :139, :162-166 (no new lookup, no network object), :174-177, :191, :274 (set-up code when set-up refuses) | " (network settings changed after the work started)"; checked at :139, :164, :176, :233. Studio display is a GUI split | none |
| FR-003 | Claude messages claude.cpp:298; batch src/gui/provider_studio.cpp:572 -> claude_batch.cpp:115; compatible chat llm.cpp:696; tool rounds via the composer session chain; model listing localserver.cpp:69 is reached from the studio local check src/gui/ai_connection_wiring.cpp:105-108 with no source | backlog.r8_062.ac01 (Passed); rounds :136-143, chain :230-235, retry/no resend :257-263 | none | model listing never gets a source from the product |
| FR-004 | tool loop src/ai/provider/toolloop.cpp:43 returns on the refused round; composer session chain | backlog.r8_062.ac01 (Passed); :140-141 (providerCalls 2, one connection), :259-263 (not resendable, no other route built), :312-316 | none | none |
| FR-005 | studio chain -> `evaluateEndpoint` inside netpolicy.cpp:320/:324 (no new matching rules) | backlog.r8_062.ac01 (Passed); lookalike table :320-349 | none | none |
| FR-006 | studio chain -> `judgeRedirect` llm.cpp:321-329 with `evaluateAtSendTime` | backlog.r8_062.ac01 (Passed); :312-317 (net.redirect names the target and its code, no lookup of it) | redirect message names target; checked at :313-314 | none |
| FR-007 | `perUserNetworkSettingsSource` netpolicy.cpp:298-303 returns nullopt -> netpolicy.cpp:323 `NetworkSettings{}` | backlog.r8_062.ac01 (Passed); :196-202 | reason ends " (<mode lost text>)" (MG-4379); checked :201 | none |
| FR-008 | callers without a source (`!live` returns set-up decision, netpolicy.cpp:321) | test_netpolicy, test_endpoint_policy, test_llm_client, test_provider_local (all tier_gate, Passed); test_mg2335 :281-296 | none | none |
| FR-009 | source reads only network settings: netpolicy.cpp:299-302 (`openUserSettings`, `loadNetworkSettings`) | backlog.r8_062.ac01 (Passed); :211-216 (no user or password in reasons) | none | none |
| FR-011 | read before the decision llm.cpp:359; also re-read after lookup llm.cpp:381-385 and during the call llm.cpp:222-225 (MG-4227) | backlog.r8_062.ac01 (Passed); :143 (reads equal attempts, literal host), :202, :234 | none | code reads more than once per request; spec text not amended |
| FR-012 | opt-in field `ProviderChainOptions::liveNetwork` include/midigenesis/qt/provider_factory.h:91, copied at provider_factory.cpp:340-342; set by the studio callers listed above | backlog.r8_062.ac01 (Passed); `chainOptionReachesTransport` :220-235 | none | none |
| FR-010 | test-only rule | backlog.r8_062.ac01 (Passed); `MG_NO_LIVE_CALLS=1` :124, stand-in on 127.0.0.1, planted resolver (:158 calls) | none | none |
| SC-001 | studio chain | backlog.r8_062.ac01 (Passed); offline :141, allowlist :165-166, local profile :193 | none | none |
| SC-002 | studio chain | backlog.r8_062.ac01 (Passed); 10-row table :345-349 equal to `evaluateEndpoint` | none | none |
| SC-003 | studio chain -> judgeRedirect | backlog.r8_062.ac01 (Passed); :315-317 (2 connections, no round 3, target never resolved) | none | none |
| SC-004 | old route | test_netpolicy, test_endpoint_policy, test_llm_client, test_provider_local, backlog.r8_048.ac01 (tier_gate, Passed) | none | none |
| SC-005 | planted revert in the test | backlog.r8_062.ac01 (Passed); `revertIgnoresLive` :355-363 | none | none |

## Gaps
- FR-003: the studio's local model listing (src/gui/ai_connection_wiring.cpp:105-108) is built without a live settings source, so its live check is reached only from tests.
- FR-011: MG-4227 reads the live settings again after the name lookup and while the call runs; FR-011 still says once per request, with no amendment or test of the new order.
