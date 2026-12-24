# Outside converge: MG-2334

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (1)

Studio chain used below ("S"): StudioAiConnection::route / peek (src/gui/ai_connection.cpp:448, :374) -> build
(src/gui/ai_connection.cpp:282) -> qt::consentRequestFor (ai_connection.cpp:286; src/qt/providersettings.cpp:353, LAN
branch :374-380) -> localConfigFrom with consent check and consent gate (ai_connection.cpp:332-339) ->
ProviderFactory::build (ai_connection.cpp:350; src/qt/provider_factory.cpp:292-297) -> OpenAiCompatibleProvider::sendOnce
(src/qt/llm.cpp:678 consent, :697 checkedOrigin) -> guardedPostJson (src/qt/llm.cpp:362-366).
Consent dialog: ConsentDialog (src/gui/consentdialog.cpp:25, shown from src/gui/mainwindow.cpp:594 and consentdialog.cpp:95)
-> describeConsentRequest (src/qt/consent.cpp:37-38).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | S to providersettings.cpp:374-377 (otherComputer, unencrypted for http); dialog consentdialog.cpp:25 -> consent.cpp:37-38 | backlog.r8_061.ac01 (lanConsentTexts); tier_gate; Passed | "Where: another computer on your local network (host:port)", "Sent unencrypted over your local network: other devices on it could read it."; checked (test :101-102) | no |
| FR-002 | S to providersettings.cpp:378-379 (localServerDataCategories, lanServerLogNoteText; no LM Studio probe :372) | backlog.r8_061.ac01 (lanConsentTexts); tier_gate; Passed | "The server on that computer may keep its own prompt log; MidiGenesis cannot check its settings."; checked (equals lanServerLogNoteText, :99) | no |
| FR-003 | S to providersettings.cpp:379 textVersion=3 (consent_store.h:47) -> grant lookup src/qt/consent.cpp:101 by version | backlog.r8_061.ac01 (lanTextVersionAsksAgain); tier_gate; Passed | dialog asked again; behaviour checked | no |
| FR-004 | S: remote -> need consent (ai_connection.cpp:332-339) -> llm.cpp:678 `consent.required`; model listing src/qt/localserver.cpp:59-61 (studio lists models only on loopback, src/gui/ai_connection_wiring.cpp:97-108, so LAN listing has no product caller) | backlog.r8_061.ac01 (lanNeedsConsentEveryPolicy); tier_gate; Passed | "allow network use for this destination and model first; nothing was sent"; code checked, text not | no |
| FR-005 | S to llm.cpp:697 -> :362-366 `net.unchecked_destination` | backlog.r8_061.ac02 (mismatchRefused, equalPassesToGuard); tier_gate; Passed | "the request would go to <a>, but consent was given for <b>; nothing was sent"; checked (both host:port and "nothing was sent", test :178-180) | no |
| FR-006 | S: ai_connection.cpp:286/339 -> provider_factory.cpp:292-297 (mismatch refusal; sets checkedOrigin). In the studio the request and config come from the same settings, so the refusal is live but only fires on divergence | backlog.r8_061.ac02 (factoryMismatchRefused, factorySetsCheckedOrigin); tier_gate; Passed | "the consent was asked for another address than the provider would use; nothing was built"; code checked, text not | no |
| FR-007 | empty checkedOrigin skips the check (llm.cpp:362); loopback branch unchanged providersettings.cpp:361-363 | backlog.r8_061.ac01 (loopbackAndClaudeUnchanged, publicCompatibleKeepsCloudText); test_consent, test_consent_gate, test_netpolicy, test_provider_local, test_llm_client; tier_gate; Passed | n/a | no |
| FR-008 | destination via origin() (providersettings.cpp:358); refusal uses hostAndPort (llm.cpp:366) | backlog.r8_061.ac01 (lanConsentTexts, no user/pw), backlog.r8_061.ac02 (mismatchRefused); tier_gate; Passed | no credentials in texts; checked | no |
| FR-009 | n/a (test-process only): tests/qt/test_mg2334_local_network_consent.cpp:85-88 sets MG_NO_LIVE_CALLS; stand-ins on 127.0.0.1 | test_mg2334_local_network_consent; tier_gate; Passed | n/a | no |
| SC-001 | as FR-001/FR-002 | backlog.r8_061.ac01; tier_gate; Passed | as FR-001 | no |
| SC-002 | as FR-004 | backlog.r8_061.ac01 (lanNeedsConsentEveryPolicy, networkObjects unchanged); tier_gate; Passed | n/a | no |
| SC-003 | as FR-005 | backlog.r8_061.ac02 (originTable); tier_gate; Passed. The table has only 3 mismatched pairs (host, port, scheme; test :203-205); IPv6, trailing dot and case appear only as equal pairs, and the table calls sameOrigin, not the send path (only mismatchRefused drives the refusal) | n/a | yes (partial) |
| SC-004 | n/a (regression) | test_consent, test_consent_gate, test_fault_consent_race, test_netpolicy, test_provider_local, test_llm_client, core.consent_policy_table, test_consent_dialog; tier_gate; Passed | n/a | no |
| SC-005 | n/a (planted revert in test) | backlog.r8_061.ac01 and .ac02 (revertFails); tier_gate; Passed | n/a | no |

## Gaps

1. SC-003 partial: fewer than 6 mismatched address pairs, and they are checked through sameOrigin, not through the send
   path's `net.unchecked_destination`. Task T017 appended to tasks.md (Phase 6: Convergence). Privacy-related (consent
   address binding) but the refusal itself is implemented and tested on one pair; no data leaves.

Notes (not gaps): a LAN server named by host name gets the cloud text (FR-001 scope is IP literals; MG-3906). The studio
lists models only on loopback, so the LAN listing refusal has no product caller (the refusal is tested directly).
