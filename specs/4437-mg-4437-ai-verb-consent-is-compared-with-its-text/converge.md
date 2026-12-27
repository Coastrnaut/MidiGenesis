# Outside converge: MG-4437 (AI verb consent is compared with its text)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (2)
The code is in place: the AI-verbs consent stores and compares a fingerprint of the question, a yes without a number reads as text 1, and a test watches the five provider texts. Its four tests passed in the gate. Missing: no gate test reads the privacy guide sentence (FR-010, SC-006). Note: none of tasks.md's boxes T001-T012 are ticked, although the code and tests exist; the planted faults T009-T011 have no log here.

Entry point (AI verbs): studio window, tab AI verbs (src/gui/studio_shell.cpp:1327 makes `AiVerbPanel`), Send `aiVerbSend` src/gui/ai_verb_panel.cpp:155, :212 -> `confirmSend` :567 -> `t->send(req)` :631 on the Claude API transport (`installApiVerbTransport` from src/gui/ai_connection.cpp:1288, made at src/gui/api_verb_transport.cpp:157) -> `ApiRouteVerbTransport::send` api_verb_transport.cpp:90 `consentCovers` -> question `askApiConsentBox` :46-49 -> `grantConsent` :104 -> route send, which checks again src/ai/api_verb_route.cpp:275. Provider consents: `ConsentStore::grantFor` src/qt/consent.cpp:91 -> `findProvider` src/workspace/consent_store.cpp:336-341; Connect Claude statement src/gui/connect_claude_dialog.cpp:21, :50. Tests: tests/gui/test_api_verb_route.cpp (G), tests/ai/budget/api_verb_route_check.cpp (A, as core.api_verb_route, tests/core/CMakeLists.txt:2454), tests/gui/test_consent_dialog.cpp (D), tests/core_standalone/mg2530_consent_rights_check.cpp (M, as backlog.r8_257.ac01, tests/privacy_provider.cmake:140). All tier_gate.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | grant stores `wording_sha256` api_verb_route.cpp:183-191; `consentCovers` :171-180 compares model, cap, key label and `wordingOf` :65 | test_api_verb_route (tier_gate, Passed) G:362-377 (another fingerprint asks again); core.api_verb_route (Passed) A:214, A:222-229 | question text (below) | none |
| FR-002 | `consentCovers` :180 fails when the field is missing | test_api_verb_route G:364-377; core.api_verb_route A:224-229 (Passed) | none | none |
| FR-003 | `wordingOf` :65 uses an empty song name and amount 0 | core.api_verb_route (Passed): song name not stored A:218, another amount still covered A:219-220 | none | none |
| FR-004 | question text `consentText` api_verb_route.cpp:108-112, shown at api_verb_transport.cpp:47 and hashed by `wordingOf` :65 | test_api_verb_route G:344-348 (shown text); core.api_verb_route A:207-210, A:226 (check inside the send refuses `route.api.consent_required`) Passed | "Allow the Claude API for the song ...? ... A song with a part marked private is never sent." checked G:344-348 | none |
| FR-005 | api_verb_transport.cpp:100-103 returns `route.api.consent_declined` before grant or send | test_api_verb_route (Passed): no request G:341, no file G:343, file bytes unchanged after a no G:371 | "the Claude API was not allowed for this song; nothing was sent" api_verb_transport.cpp:102; not checked | none |
| FR-006 | the texts: `ConsentRequest` words in src/qt/consent.cpp and `ConnectClaudeDialog::consentStatement` connect_claude_dialog.cpp:21; numbers in include/midigenesis/workspace/consent_store.h:38-49 | test_consent_dialog (Passed): five rows D:198-238, check and message D:241-251 | the five texts, word for word D:207-237 | none |
| FR-007 | read: consent_store.cpp:83 (no field = `kFirstConsentTextVersion` consent_store.h:49), match :341; import: src/qt/consent.cpp:86 | backlog.r8_257.ac01 (Passed) M:84-88; test_consent_dialog `importedYesCountsForTheFirstText` D:282-295 (Passed) | none | none |
| FR-008 | write: consent_store.cpp:51 writes `text_version` only above 1 | backlog.r8_257.ac01 (Passed) M:90-93, keys M:110 | none | none |
| FR-009 | no wording change; words fixed in the tests | test_api_verb_route G:344-348, test_consent_dialog D:207-237 (Passed) | as FR-004, FR-006 | none |
| FR-010 | doc: docs/guides/privacy-security.md:329-331 ("comes again ... when an update of the studio changes the text of the question") | none: no registered test reads this sentence | guide text; not checked | missing test of the guide text |
| FR-011 | tests use script and fake providers only | test_api_verb_route (`provider(...)` fake, G:319), core.api_verb_route (`ScriptProvider` A:202) Passed | n/a | none |
| SC-001 | as FR-001 | test_api_verb_route G:362-377; core.api_verb_route A:227-228 (0 requests on an old yes) Passed | as FR-004 | none |
| SC-002 | as FR-001; new route = new start | test_api_verb_route G:352-353, G:376-377 (each send builds a new route, G:318-322); core.api_verb_route A:220 (Passed) | none | none |
| SC-003 | as FR-006 | test_consent_dialog (5 rows, Passed) D:198-251 | as FR-006 | none |
| SC-004 | as FR-009 | as FR-009 (Passed) | as FR-009 | none |
| SC-005 | as FR-004 and FR-011 | test_api_verb_route, core.api_verb_route (Passed) | as FR-004 | none |
| SC-006 | as FR-010 | none | as FR-010 | missing test of the guide text |

## Gaps
- FR-010: the privacy guide says it (privacy-security.md:329-331), but no gate test checks the sentence.
- SC-006: as FR-010.
