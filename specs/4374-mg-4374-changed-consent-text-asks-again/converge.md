# Converge: MG-4374 (a changed consent text asks again)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4374/. Nothing is missing, nothing contradicts the spec, nothing was added beyond it; no task was appended.

Route = src/qt/cli_studio_route.cpp; window test = tests/gui/test_cli_send_preview.cpp; route test = tests/qt/test_claude_cli_studio_route.cpp.

| Item | Met by | Test |
|---|---|---|
| FR-001, FR-002 | Route:416 consentFitsText (a missing fingerprint is never equal), :423 hasConsent | window test aConsentToAnotherTextAsksAgain, rows "another text", "no fingerprint", "damaged fingerprint" |
| FR-003 | src/gui/cli_send_preview.cpp:189, before the usage report is read | same: the text shown is today's, no usage log, no start |
| FR-004 | src/gui/cli_send_preview.cpp:204-207 | same: refused twice, 0 starts, stored entry unchanged |
| FR-005 | Route:427 recordConsent | same: after the yes and a reload no question; theSameTextDoesNotAskAgain |
| FR-006 | Route:515 facts | route test sendRefusesAConsentToAnotherText |
| FR-007 | Route:423-424 (version, model and withdrawn as before) | route test, the consent test before it (unchanged) |
| FR-008 | src/qt/cli_studio_route.cpp:398, the text is unchanged | route test consentWordingIsTheApprovedText |
| FR-009 | docs/guides/privacy-security.md, "Your consent" | read |
| FR-010 | research.md, section 3 | read |
| FR-012 | docs/guides/privacy-security.md, "Text that is kept without transcripts", "What the song itself holds" | read against src/workspace/chart_project.cpp:123, src/gui/ai_verb_panel.cpp:714 and :767, src/orchestration/sentence_song.cpp:243 and :261, src/orchestration/candidates/candidate_flow.cpp:544 |
| FR-011 | the stand-in fake_claude_cli | all of the above |
| SC-001, SC-003 | as FR-001 to FR-004 | aConsentToAnotherTextAsksAgain |
| SC-002 | as FR-005 | aConsentToAnotherTextAsksAgain (second window), theSameTextDoesNotAskAgain |
| US1/AC1-AC4 | as FR-001 to FR-005 | aConsentToAnotherTextAsksAgain |
| US2/AC1, AC2 | as FR-005; the entry's own version is used for its text | theSameTextDoesNotAskAgain |
| US3/AC1 | as FR-006 | sendRefusesAConsentToAnotherText |
