# Outside converge: MG-1290

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged (0 gaps)

Note: every box in tasks.md is still `[ ]` although the code and tests for T001-T014 are present at fc642405e1
(left untouched here: an outside converge ticks no box).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 separate rights record | `studio consent rights` row studio_provider.cpp:1305 -> cmdConsentRights :746 -> origin from ai::sendrights::materialOf :722 -> ws::recordRightsAnswer/clearRightsAnswer :757-758 -> consent_store.cpp:517; struct RightsAnswer consent_store.h:86, ConsentSnapshot::rightsAnswers :99, load consent_store.cpp:284-286 | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (one record replaced, keys checked rights_answer_check.cpp:162-165) | - | no |
| FR-002 imported only, origin from metadata | `studio consent rights` row studio_provider.cpp:1305 -> cmdConsentRights :746 -> origin from ai::sendrights::materialOf :722 -> ws::recordRightsAnswer/clearRightsAnswer :757-758 -> consent_store.cpp:517; refusal studio_provider.cpp:753, code table studio_core.cpp:124 (exit 7) | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (:181, :213); cli.r6_parity_execute (consent-rights.jsonl, exit 7); tier_gate; Passed | "this song was not read from a MIDI file or a song text: there is no rights question; nothing was recorded"; code checked, text not | no |
| FR-003 rights and send consent apart | `studio consent rights` row studio_provider.cpp:1305 -> cmdConsentRights :746 -> origin from ai::sendrights::materialOf :722 -> ws::recordRightsAnswer/clearRightsAnswer :757-758 -> consent_store.cpp:517; revokeAll keeps answers | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (grants byte-equal :163, revokeAll keeps :195-197); test_send_rights (theAnswerIsKeptApartFromSendConsent, tests/gui/test_send_rights.cpp:227); tier_gate; Passed (grants()==0) | - | no |
| FR-004 view lists yes/no/not answered | `studio consent show` row studio_provider.cpp:1279 -> cmdConsentShow :771 -> rights block :729-742, j["rights"] :807 -> ws::findRightsAnswer | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (:160, :176, :183, :200) | note "A rights answer is not permission to send; send consent is listed under consents and provider_grants." (studio_provider.cpp:742); not checked | no |
| FR-005 grant never read as answer | `studio consent show` row studio_provider.cpp:1279 -> cmdConsentShow :771 -> rights block :729-742, j["rights"] :807 -> ws::findRightsAnswer | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (sendScopeIsNotAnAnswer :96, planted F1 :151) | - | no |
| FR-006 record, clear, --dry-run | `studio consent rights` row studio_provider.cpp:1305 -> cmdConsentRights :746 -> origin from ai::sendrights::materialOf :722 -> ws::recordRightsAnswer/clearRightsAnswer :757-758 -> consent_store.cpp:517; dry run :755, :762 | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (:158, :189-192 file unchanged, :199) | outcome recorded/cleared/would_record/would_clear; checked | no |
| FR-007 window keeps the answer before sending | studio window AI verbs dock studio_shell.cpp:1327-1330 (setRightsRecorder) -> Send button ai_verb_panel.cpp:212 -> confirmSend :567 -> rightsRecorder_ :605-609 -> qt/consent.cpp:191 -> consent_store.cpp:517 | test_send_rights (theAnswerIsKeptApartFromSendConsent, tests/gui/test_send_rights.cpp:227); tier_gate; Passed (No kept, 0 sends; Yes kept, 1 send; asked again; failed write sends nothing) | "Your answer, Yes or No, is kept on this computer beside your send permissions. A kept Yes never sends anything." (ai_verb_panel.cpp:594), checked by contains("is kept on this computer"); "Nothing was sent: your answer about this imported song could not be stored (%1)." (:609), checked by code in status | no |
| FR-008 old store bytes unchanged | `studio consent show` row studio_provider.cpp:1279 -> cmdConsentShow :771 -> rights block :729-742, j["rights"] :807 -> ws::findRightsAnswer; serialize writes the list only when not empty consent_store.cpp:134-140 | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (:147, :152); cli.r6_consent_single_store; backlog.r8_257.ac01; tier_gate; Passed | - | no |
| FR-009 offline, no credentials, no registry row | n/a (constraint); scratch store via MIDIGENESIS_CONSENT_STORE in the test, record keys limited (:165) | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed | - | no |
| FR-010 named tests + planted faults | n/a (test process) | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (F1 :151, F2 :203-211); test_send_rights (theAnswerIsKeptApartFromSendConsent, tests/gui/test_send_rights.cpp:227); tier_gate; Passed (planted dropping dialog) | - | no |
| SC-001 yes and no read back after reopen | `studio consent rights` row studio_provider.cpp:1305 -> cmdConsentRights :746 -> origin from ai::sendrights::materialOf :722 -> ws::recordRightsAnswer/clearRightsAnswer :757-758 -> consent_store.cpp:517 then `studio consent show` row studio_provider.cpp:1279 -> cmdConsentShow :771 -> rights block :729-742, j["rights"] :807 -> ws::findRightsAnswer | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (:155-160, answerSurvives :209-211) | - | no |
| SC-002 0 send records change / 0 answers change | as FR-003 | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed | - | no |
| SC-003 both planted faults fail | n/a (test) | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed | - | no |
| SC-004 older store unchanged byte for byte | as FR-008 | backlog.mg_1290.ac01_rights_answer; tier_gate; Passed (:147, :152) | - | no |

## Gaps

None. Minor notes (not gaps): the `consent show` note text and the refusal message text are not checked by any test
(only their codes and fields are); tasks.md boxes are unticked.
