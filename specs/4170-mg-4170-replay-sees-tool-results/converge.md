# Outside converge: MG-4170

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Entry points: recording through the provider factory's audit layer (src/qt/provider_factory.cpp:500 ->
RecordingProvider::send, src/ai/consent/audit.cpp:599-601); replay through `studio role run --provider replay:<audit>`
(src/cli/studio/studio_provider.cpp:166 -> ReplayProvider::send audit.cpp:761-773 -> message shown by
src/mcp/studio/studio_roles.cpp:488-489, code mapped at :100).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 v2 covers tool calls/results | provider_factory.cpp:500 -> audit.cpp:600 | core.provider_ops (tier_gate, Passed); core.mg4170_replay_tool_results (tier_gate, Passed) | n/a | met |
| FR-002 tool-free v2 == v1 | same | core.provider_ops (Passed) | n/a | met |
| FR-003 new records store v2 | audit.cpp:599, written :239 | core.provider_ops (Passed) | n/a | met |
| FR-004 absent = v1, other values `audit.format` | auditFromJson audit.cpp:382-387 | core.provider_ops (Passed) | "unknown request_hash_version" checked | met |
| FR-005 replay compares own version, `replay.diverged` names record + version | audit.cpp:769-773 via studio_provider.cpp:166 | core.mg4170_replay_tool_results (Passed) | "the request differs from record <seq> ... fingerprint version <v>" checked | met |
| FR-006 other v1 users keep values | one-argument requestHash callers unchanged | core.provider_ops (Passed) | n/a | met |
| FR-007 recorded-fields guide, hash only | docs/guides/privacy-security.md | docs.audit_fields (tier_fast;tier_gate, Passed) | field names checked | met |
| FR-008 v1 kept, cause message, redaction clause | audit.cpp:601, :761-773; studio_roles.cpp:488 | core.mg4170_replay_tool_results (Passed); test_audit divergenceAfterRedactionNamesTheRedaction (tier_gate, Passed) | "only in a tool call or tool result", "a tool that returns a new id or revision", "an earlier answer was redacted": checked | met |
| SC-001 changed song -> diverged, 0 proposals | studio role run | core.mg4170_replay_tool_results (Passed) | | met |
| SC-002 unchanged song -> 0 divergences | same | same (Passed) | | met |
| SC-003 old audits read as v1 | as FR-004 | core.provider_ops (Passed) | | met |
| SC-004 plant role+text only fails | | plant log group-logs/g1/plant-4170-sc004-role-text-only.log: core.mg4170_replay_tool_results Failed | | met |
| SC-005 tool-free unchanged | | core.provider_ops (Passed) | | met |
| SC-006 person reads cause | studio_roles.cpp:488-489 | core.mg4170_replay_tool_results (Passed) | | met |
| SC-007 3 of 3 redacted recordings name redaction | audit.cpp:761-771 | test_audit (Passed); core.mg4170 step 4 | | met |

Gaps: 0. Note (no code gap): T023 stays open; its plant log (group-logs/g1/plant-4170-tool-blamed-after-redaction.log)
ran only core.mg4170_replay_tool_results (red), not test_audit. tasks.md unchanged.
