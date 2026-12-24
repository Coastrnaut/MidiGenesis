# Converge MG-2528
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points used below. Studio: wizard compose, src/gui/mainwindow.cpp:2157 `composeFromWizard` -> :2162
`composeWithProvider` (Claude) or :2163 `composeWithLocalLlm` (server on this computer). The role dispatcher
`RoutedDispatcher::dispatch` (src/orchestration/routing.cpp:226-311) has no caller in src/ outside its own file (grep of
src/ for `RoutedDispatcher`; the spec's Assumptions say so too), so everything that lives only in it is "not reached".
Gate tests: all named tests are registered tier_gate in ctest-fc64-names.tsv and Passed in test-product.log:
backlog.r8_255.ac01 (#125), ac02 (#126), ac03 (#127), ac04 (#128), core.provider_routing (#124), test_consent_dialog (#1582),
test_sent_effort_adapters (#1365), test_consent (#1301). backlog.r8_255.* run tests/core_standalone/routing_privacy_check.cpp
(registered tests/core/CMakeLists.txt:399ff).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | Studio Claude plan: mainwindow.cpp:2162 -> :2208 composeWithProvider -> :2227-2230 `outboundSummary(structuredPlanRequest(...))` prepended to the consent request -> :2231 ensureConsent -> consentdialog.cpp:25 `describeConsentRequest` (src/qt/consent.cpp:40). The routed-job summary (routing.cpp:258 `rec.outbound`) is not reached (dispatcher has no product caller) | backlog.r8_255.ac01 (tier_gate, Passed) tests the dispatcher only | "This job sends: %1. If the answer cannot be used, ..." (mainwindow.cpp:2229): checked by no test (no test contains it) | partial: routed-job summary not reached; studio job line untested |
| FR-002 | Parts and tools: src/qt/providersettings.cpp:353 consentRequestFor -> :367-368 outboundFields, used by mainwindow.cpp:2224 and src/qt/claude_connect_service.cpp:150; declined: mainwindow.cpp:2231-2233 returns before any job. The "declined before send" `routing.profile_unavailable` record with class consent_declined is written only by routing.cpp:263-270 (not reached) | test_consent_dialog (tier_gate, Passed); backlog.r8_255.ac01 (Passed) for the record | "Parts a request can have: ...", "Tools the model can be offered (many jobs offer none): ..." checked by test_consent_dialog (tests/gui/test_consent_dialog.cpp:78-81, planted removal :138); "Not sent: network use was not allowed." checked by no test | partial: the declined call-log record is not reached |
| FR-014 | consentRequestFor sets textVersion (providersettings.cpp:363, :380); versions include/midigenesis/workspace/consent_store.h:43-47 (4, 5, 3); read at src/qt/consent.cpp:101 | test_consent_dialog slots providerTextsKeepTheirNumbers, anEarlierYesIsAskedAgainAndCountsForOneKindOnly (tests/gui/test_consent_dialog.cpp:198-255; Passed) | the dialog is shown again (same texts as FR-002) | none |
| FR-003 | src/ai/consent/outbound_summary.cpp:8-29 (names and counts only; tool names redacted), used by mainwindow.cpp:2230 | backlog.r8_255.ac01 (Passed; planted secret in system text) | - | none |
| FR-004 | not reached: suggestRemote (routing.cpp:~200-218, called :269, :277, :295) only from the dispatcher | backlog.r8_255.ac02 (Passed) | suggestion line text: shown to nobody in the product | not reached |
| FR-012 | not reached: `rec.outbound` for every remote job only in the dispatcher (routing.cpp:258) | backlog.r8_255.ac01 (Passed) | - | not reached |
| FR-005 | not reached (dispatcher) | backlog.r8_255.ac02 (Passed; remote mock sends 0) | - | not reached |
| FR-013 | mainwindow.cpp:2163 -> :2322 composeWithLocalLlm -> :2356 entry StudioComposeLocal -> factory build -> src/qt/provider_factory.cpp:375 planReasoning_ = kDefaultPlanReasoning -> :199 `req.reasoning` | test_sent_effort_adapters (Passed; tests/qt/test_sent_effort_adapters.cpp:141 body reasoning_effort "low", :143 connection check without it) | - | none |
| FR-006 | Plan-request default: src/orchestration/llm_song_plan.cpp:479 (low unless a valid setting is given); the dispatcher half ("routed to a local profile ... the role dispatcher MUST NOT drop it") is not reached | backlog.r8_255.ac03 (Passed) | - | partial: routed half not reached |
| FR-007 | not reached: keptRequest/keptDigest/nextStep only at routing.cpp:262-270 | backlog.r8_255.ac04 (Passed) | next-step sentences (e.g. "Allow network use ...") shown to nobody in the product | not reached |
| FR-008 | not reached (dispatcher; routing.cpp:250-254 keeps MG-484's message) | backlog.r8_255.ac04 (Passed, P5) | - | not reached |
| FR-009 | routing tables read by the product through src/shell/project_header.cpp (includes orchestration/routing.h); new record fields optional in dispatchRecordToJson (written only by the dispatcher) | core.provider_routing (Passed), backlog.r8_255.ac0* | - | none |
| FR-010 | test rule: routing_privacy_check uses fakes only | backlog.r8_255.ac01..ac04 (Passed) | - | none |
| FR-011 | test rule: planted reversions inside routing_privacy_check.cpp (P2 :168-170, P4 :228-229, P5 :236; P1 in ac01) | backlog.r8_255.ac01..ac04 (Passed) | - | none |
| SC-001 | studio decline returns before any job (mainwindow.cpp:2231-2233); dispatcher decline not reached | backlog.r8_255.ac01 (Passed) counts sends for the dispatcher only; the studio decline path has no zero-send check in this feature's tests | - | partial: studio decline path not measured |
| SC-002 | outbound_summary.cpp:8, mainwindow.cpp:2230 | backlog.r8_255.ac01 (Passed) | - | none |
| SC-003 | not reached (dispatcher) | backlog.r8_255.ac02 (Passed) | - | not reached |
| SC-004 | provider_factory.cpp:375 via mainwindow.cpp:2356 | test_sent_effort_adapters (Passed), backlog.r8_255.ac03 (Passed) | - | none |
| SC-005 | not reached (dispatcher) | backlog.r8_255.ac04 (Passed) | - | not reached |

## Gaps
1. FR-004, FR-005, FR-007, FR-008, FR-012, SC-003, SC-005: implemented and gate-tested only inside `RoutedDispatcher`,
   which has no product caller (CLI, MCP or studio). The remote suggestion, the kept request with its digest, the next
   step and the per-job call-log summary reach no person. The spec's Notes propose a new id for a product route.
2. FR-001: the routed-job outbound summary is not reached; the studio's own "This job sends: ..." consent line
   (mainwindow.cpp:2229) is reached but no test checks it.
3. FR-002: the "declined before send" call-log record is not reached; the studio's "Not sent: network use was not
   allowed." message is not checked by a test.
4. FR-006: the dispatcher half (a routed local plan keeps "low") is not reached; the studio half is covered by FR-013.
5. SC-001: zero sends after a declined consent are measured only for the dispatcher, not for the studio path that is
   in use.
