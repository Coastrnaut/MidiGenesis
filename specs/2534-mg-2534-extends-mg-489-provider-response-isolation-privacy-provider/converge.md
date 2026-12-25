# Outside converge: MG-2534

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps**

Product entry points searched: src/cli*, src/mcp, src/studio, src/gui. Ingestion is reached from product paths:
`ingestRoleResultJson` from src/orchestration/contextual_actions.cpp:613,810, full_song_workflow.cpp:56,
parallel_roles.cpp:446, revision_request.cpp:447, variants/variant_jobs.cpp:661; `ingestToolRun` from the MCP role tools
src/mcp/role_ingestion.cpp:19. The role policy runs inside them (result_ingestion.cpp:718) and in the propose tool
(song_tools.cpp:611). Isolation runs in the factory's outer provider (src/qt/provider_factory.cpp:39).
`correctionOfferFor` / `askAgainRequest` (src/orchestration/correction_offer.cpp:8,22) have no caller outside tests.
The per-adapter redirect test (T013/T014, `backlog.r8_261.ac01_http_redirect`) was moved to a split and is not
registered at this commit. T006 and T020 are unticked and plan.md has no Results section.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 route table, missing-route check | data table src/ai/provider/provider_routes.cpp:8; check missingRoutes() :49 is a test check by design | backlog.r8_261.ac01 (tier_gate, Passed) | n/a | met |
| FR-002 two unoffered-tool layers | provider_factory.cpp:39 isolateResponse; toolloop dispatch; ingestion from the callers above | backlog.r8_261.ac01 (Passed); test_response_isolation_chain (tier_gate, Passed) | codes `response.unexpected_tool`, `tool.unknown`, `ingest.tool_call` checked | met |
| FR-003 every HTTP route refuses 3xx with `net.redirect` | existing judgeRedirect in src/qt/llm.cpp | per-adapter test not registered (split); test_redirect_allowlist (tier_gate, Passed) covers the shared transport only | `net.redirect` | gap: per-adapter proof (Messages, batch, models/connect, local server, local detect) not in the gate |
| FR-004 quarantine leaves song byte-identical | ingestion callers above | backlog.r8_261.ac02 (Passed) | n/a | met |
| FR-005 whole-or-nothing, truncation refused | ingestion callers above | backlog.r8_261.ac04 (Passed) | n/a | met (T006 left open: "no change needed" not recorded in plan) |
| FR-006 critique-only role refused | result_ingestion.cpp:718; song_tools.cpp:611 | backlog.r8_261.ac03 (Passed) | "this role does not propose changes" checked | met |
| FR-007 unknown role old route | same | backlog.r8_261.ac03 (Passed) | n/a | met |
| FR-008 correction offer, writes/sends nothing | not reached (correction_offer.cpp:8 test-only) | backlog.r8_261.ac05 (Passed) | offer lines checked in test only; never shown | gap: not reached |
| FR-009 only the person may ask again, via consent/budget/outbound display | not reached (correction_offer.cpp:22 test-only) | backlog.r8_261.ac05 (Passed) | n/a | gap: not reached (consent/no-resend promise proven on the function only) |
| FR-010 repair bound, isolation denials not repaired | requestPlanStructured (src/ai/provider/structured.cpp) behind the factory | backlog.r8_261.ac06 (Passed, test-local wrapper mirroring the factory); test_response_isolation_chain (Passed) | n/a | met |
| FR-011 zero outbound in tests | tests | all above | n/a | met |
| SC-001 | as FR-004/005 | ac02, ac04 (Passed) | | met |
| SC-002 | as FR-006 | ac03 (Passed) | | met |
| SC-003 both layers + every HTTP route refuses redirect | as FR-002/003 | ac01 (Passed); per-adapter redirect not registered | | gap: redirect half not in the gate |
| SC-004 offer with 0 quotes, 0 sends | not reached | ac05 (Passed) | | gap: not reached |
| SC-005 | as FR-010 | ac06 (Passed) | | met |
| SC-006 old tests unchanged | | test_response_isolation, test_response_isolation_chain (Passed) | | met |

Gaps: 5 (FR-003, FR-008, FR-009, SC-003 redirect half, SC-004). First gap: correction offer and person-only "ask again"
have no product caller.
