# Outside converge: MG-4171

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps**

Note: the group table title ("keep, look at and delete the session audit, with its retention") differs from this
spec folder's FRs (redaction of kept tool calls in the audit transcript). This converge reads the spec as written.

Product path: every studio/CLI provider chain is built by src/qt/provider_factory.cpp, which pushes
`RecordingProvider(*cur, *chain->audit_, o.auditTranscript, policy)` (provider_factory.cpp:500); its send
(src/ai/consent/audit.cpp:492) keeps tool calls through the shared `redactJson` (audit.cpp:61, :466;
src/ai/consent/privacy.cpp:352, also used by sanitizeRequest at privacy.cpp:402). But `ProviderOptions::auditTranscript`
(include/midigenesis/qt/provider_factory.h:124) defaults to false and no product code sets it: the only writers are
tests/qt/test_provider_factory.cpp and tests/tools/provider_smoke_lib.cpp. So in the product the transcript is always
off: FR-004 holds on every real send, and FR-001..FR-003 (the transcript-on behaviour) are reached only from tests.
No studio control or CLI flag turns the audit transcript on (the provider studio's retention spin box,
src/gui/provider_studio.cpp:386-391,980, governs the workspace TranscriptPort, not this audit transcript).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 kept tool call input redacted by the shared rule | not reached: transcript never on in the product (provider_factory.h:124, no setter in src/) | test_audit `toolCallsAreRedactedLikeText`, `credentialNamesAreRedactedInToolCalls` (tier_gate, Passed) | `[secret]` marker checked in test | gap: not reached |
| FR-002 kept request text lists tool calls/results | not reached (audit.cpp:61) | test_audit (Passed) | line form checked in test | gap: not reached |
| FR-003 redaction flag covers answer and tool input | not reached | test_audit `flagCoversWhatAReplayServes`, core.mg4170_replay_tool_results (tier_gate, Passed) | n/a | gap: not reached |
| FR-004 nothing kept with transcript off | reached: every product chain, provider_factory.cpp:486,500 with auditTranscript false | test_audit `nothingKeptWithoutTranscript` (Passed) | n/a | met |
| FR-005 hashes from the exchange as sent | reached: RecordingProvider::send audit.cpp:492 | test_audit, test_audit_replay (tier_gate, Passed) | n/a | met |
| FR-006 field list and format version unchanged | reached | core.r6_audit_fields, docs.audit_fields (tier_gate, Passed) | n/a | met |
| FR-007 recorder free of UI and network | src/ai/consent is mg_core | governance.qt_free_core (gate guard) | n/a | met |
| SC-001 0 planted values in kept parts and saved file | not reached (transcript on only in tests) | test_audit, test_audit_replay `savedFileHoldsNoCredentialOfAToolCall` (Passed) | n/a | gap: not reached |
| SC-002 flag 4 of 4 | not reached | test_audit (Passed) | n/a | gap: not reached |
| SC-003 transcript off: 0 planted values | reached (default) | test_audit (Passed) | n/a | met |
| SC-004 existing audit/replay assertions unchanged | n/a | test_audit, test_audit_replay, core.mg4170_replay_tool_results (Passed) | n/a | met |
| T013 planted patch run | open; no log in the spec folder | n/a | n/a | gap: open task (low) |

Gaps: 6 (FR-001..FR-003, SC-001, SC-002 not reached because no product path turns the audit transcript on; T013 open).
Privacy direction: safe (the product keeps no transcript), but the redaction promise is unproven on any product path,
and a person cannot turn the transcript on. First gap: auditTranscript has no product setter.
