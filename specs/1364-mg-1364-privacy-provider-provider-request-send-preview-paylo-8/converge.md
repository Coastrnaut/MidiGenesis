# Outside converge: MG-1364

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps**

Product entry points searched: src/cli*, src/mcp, src/studio, src/gui. Studio sends go through the provider factory chain
(src/qt/provider_factory.cpp:460 wraps every chain in PrivacyFilteredProvider; send at src/ai/consent/privacy.cpp:440-447)
and the studio's verb API route (src/gui/ai_connection.cpp:1207-1244 creates ApiVerbRoute; src/gui/api_verb_transport.cpp:17).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result in join-r1-product.log) | (c) user-visible promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 keyed resend only, once | open line writes `resend_key` on every studio verb send (src/ai/api_verb_route.cpp:372, via ai_connection.cpp:1244); `ApiVerbRoute::resend` (api_verb_route.cpp:245) has no caller in src/ (CLI, MCP or studio) | backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency (tier_gate, Passed); core.api_verb_route (Passed) | refusal codes route.api.resend_used / resend_no_key / resend_not_uncertain checked in test only | gap: resend not reached (no person can resend an uncertain call; the guard is proven only in the test) |
| FR-002 per-role payload declaration and audit before send | missing: no payload_policy.h/.cpp, no `auditPayload` or `privacy.payload_undeclared` anywhere in src/ or include/ (T002, T008 unticked); PrivacyFilteredProvider::send (privacy.cpp:440-447) sends with no payload audit | backlog.cap_0078.ac02_check_provider_payload_against_paylo not registered | none | gap: missing (privacy/egress) |
| FR-003 tool results redacted and capped; no non-loopback listen | redaction existing (r6 tool-result redaction); no `listen(` in src/ today, but the loopback guard check (mode `loopback`, T007) does not exist: payload_guard_check.cpp:59 has mode `brief` only | backlog.cap_0078.ac03_redact_cap_tool_result_sent_provider (tier_gate, Passed; runs r6_tool_result_redaction_check); no loopback test | none | gap: loopback guard test missing (partial) |
| FR-004 tempo/mood words kept, conflicts counted | provider_factory.cpp:460 -> privacy.cpp:444 sanitizeRequest -> redactText; count at privacy.cpp:134 | backlog.cap_0078.ac04_redact_personal_term_brief_keeping_i (tier_gate, Passed) | n/a | met |
| FR-005 no second account except 401/403 | failover_policy.cpp:57 (existing, MG-493 chain) | backlog.cap_0078.ac05_refuse_alternate_account_provider_fa (Passed); core.failover_policy_standalone (Passed) | n/a | met (T012 unticked; ac05 runs the existing failover_policy_core_check) |
| FR-006 relay/tunnel/unlisted hosts refused | existing redirect allowlist | backlog.cap_0078.ac06_refuse_relaying_host_side_channel (tier_gate, Passed) | n/a | met |
| FR-007 no provider calls in tests | tests use scripted providers | all above | n/a | met |
| SC-001 0 / 1 requests in resend cases | not reached (as FR-001) | ac01 (Passed) | | gap: not reached |
| SC-002 planted undeclared field caught | missing | none registered | | gap: missing |
| SC-003 tempo/mood words survive | as FR-004 | ac04 (Passed) | | met |
| SC-004 0 second-account uses for 429/402/500 | as FR-005 | ac05 (Passed) | | met |

The spec's own split (MG-1364a/b/c) shows US2 (MG-1364b: payload declaration, audit, loopback guard) was never built.

Gaps: 5 (FR-001 not reached, FR-002 missing, FR-003 loopback guard missing, SC-001 not reached, SC-002 missing).
