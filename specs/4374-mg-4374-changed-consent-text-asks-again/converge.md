# Outside converge: MG-4374

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (1)

Entry point: an AI action of the studio window (AI Regenerate / Vary / Revise, `create`) with Claude Code (subscription) chosen ->
the "cli" verb transport installed by src/gui/ai_connection_wiring.cpp:181/:188 (`installCliVerbTransport`, src/gui/cli_verb_transport.cpp:172)
-> `route_->prepare` cli_verb_transport.cpp:63 -> send window `CliSendPreviewDialog` :75 -> **Send** `pressSend` src/gui/cli_send_preview.cpp:281
-> Offline check :286 -> `route_.hasConsent` :292 (src/qt/cli_studio_route.cpp:423 -> `consentFitsText` :418) -> question with
`consentWording` :293-305 -> refusal `consent.required` :307-309, or `recordConsent` :311 (cli_studio_route.cpp:429). The usage read is
behind the same check (cli_send_preview.cpp:188, :223). Send without the window: `CliStudioRoute::facts` cli_studio_route.cpp:530-534.
Refusal outcome: cli_verb_transport.cpp:88-91 (failureCode), outcome line `recordOutcome` :151-169 (`outcomes.jsonl`).
Tests (whole-program Qt tests, offscreen, stand-in fake_claude_cli): `test_cli_send_preview` (tests/gui/test_cli_send_preview.cpp:160-231)
and `test_claude_cli_studio_route` (tests/qt/test_claude_cli_studio_route.cpp:309-340); both tier_gate, Passed in gate 2.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 consent counts only for today's text with the entry's version and model | cli_send_preview.cpp:292 -> cli_studio_route.cpp:423, :418 | test_cli_send_preview `aConsentToAnotherTextAsksAgain` row "another text"; tier_gate; Passed | - | no |
| FR-002 no fingerprint does not count | as FR-001 (an empty fingerprint never equals) | same test, rows "no fingerprint", "damaged fingerprint"; Passed | - | no |
| FR-003 ask with today's full text before any program start, also before the usage read | cli_send_preview.cpp:292-305; usage read gated :188, :223 | same test: shown text == `consentWording(...)`, no usage log file, `programStarts()==0`; Passed | the consent question (today's wording); checked byte for byte against `consentWording` | no |
| FR-004 refusal starts/sends/stores nothing; a record without text names the refusal | cli_send_preview.cpp:307-309; cli_verb_transport.cpp:88-91 -> outcome line :151-169 | same test: refused twice, 0 starts, stored consents unchanged, no rec.json; Passed. No test reads the `outcomes.jsonl` line or the draft entry after a consent refusal | "consent.required: Claude Code was not allowed for this project; nothing was sent." (cli_send_preview.cpp:308); code checked, sentence not | yes: the refusal record (`outcomes.jsonl` line, draft entry) is not tested |
| FR-005 yes stored with today's fingerprint; no question again, also after restart | cli_studio_route.cpp:429 | same test (second window after reopen: `asked` stays 3); `theSameTextDoesNotAskAgain`; Passed | - | no |
| FR-006 send itself follows the rule, `consent.required` | cli_studio_route.cpp:530-534 (`facts`) | test_claude_cli_studio_route `sendRefusesAConsentToAnotherText`; Passed; planted-4374-no-comparison caught by it (C:/GIT/MidiGenesis-tmp/big-gate-1223/work/plants/results.tsv) | - | no |
| FR-007 version, model, withdrawn rules unchanged | cli_studio_route.cpp:425 (withdrawn), version/model in `prepare`/`facts` | the earlier consent cases of test_claude_cli_studio_route; `theSameTextDoesNotAskAgain` (another spelling of the version); Passed | - | no |
| FR-008 consent text unchanged by this feature | `consentWording` | test_claude_cli_studio_route `consentWordingIsTheApprovedText`; Passed | the approved wording; yes | no |
| FR-009 guide: a changed text asks again | n/a (doc): docs/guides/privacy-security.md:257-258 "When an update of the studio changes the text of the question, you are asked again." | n/a | guide sentence | no |
| FR-010 other stored consents looked at | n/a (process): research.md section 3 (":18") | n/a | - | no |
| FR-011 stand-in only | tests use fake_claude_cli (`openRoute`, version "0.0.0-fake") | both tests; Passed | - | no |
| FR-012 guide says what the song holds of an answer | n/a (doc): docs/guides/privacy-security.md:301 "**What the song itself holds.**" | n/a | guide passage | no |
| SC-001 new text: 100% ask, 0 sent on an old yes | as FR-001..FR-003 | `aConsentToAnotherTextAsksAgain` (3 rows); Passed | - | no |
| SC-002 same text: 0 further questions, also after restart | as FR-005 | `aConsentToAnotherTextAsksAgain` second window, `theSameTextDoesNotAskAgain`; Passed | - | no |
| SC-003 0 starts and 0 sends after refusal | as FR-004 | `programStarts()==0`, no rec.json; Passed | - | no |
| SC-004 0 bytes of the text changed; 0 real program or provider | as FR-008, FR-011 | `consentWordingIsTheApprovedText`; stand-in in all cases; Passed | - | no |
| US1-US3 acceptance scenarios | as above | as above | - | no |

## Gaps

1. FR-004: after a consent refusal, the record without text (the `outcomes.jsonl` line and the send's entry in a draft) is not tested to name
   the refusal; the window test checks only the code, the starts and the unchanged consent. Consent-related, record only: nothing is sent.

Note: planted-4374-no-comparison was run against test_claude_cli_studio_route and test_verb_reply_kept only (caught); the window test
test_cli_send_preview was not in that plant run, so T011's "the rows of T003 fail" is not shown.

tasks.md got `## Phase 7: Convergence` with T014 for gap 1 (no earlier task covers the refusal record). All task boxes T001-T013 are
unticked although both tests passed in gate 2. Money: none. Consent: gap 1 is about the record of a refused consent, not about a send.

## Earlier converge (author's, kept)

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
| FR-008 | the text changes only with MG-4398 | route test consentWordingIsTheApprovedText |
| FR-009 | docs/guides/privacy-security.md, "Your consent" | read |
| FR-010 | research.md, section 3 | read |
| FR-012 | docs/guides/privacy-security.md, "Text that is kept without transcripts", "What the song itself holds" | read against src/workspace/chart_project.cpp:123, src/gui/ai_verb_panel.cpp:714 and :767, src/orchestration/sentence_song.cpp:243 and :261, src/orchestration/candidates/candidate_flow.cpp:544 |
| FR-011 | the stand-in fake_claude_cli | all of the above |
| SC-001, SC-003 | as FR-001 to FR-004 | aConsentToAnotherTextAsksAgain |
| SC-002 | as FR-005 | aConsentToAnotherTextAsksAgain (second window), theSameTextDoesNotAskAgain |
| US1/AC1-AC4 | as FR-001 to FR-005 | aConsentToAnotherTextAsksAgain |
| US2/AC1, AC2 | as FR-005; the entry's own version is used for its text | theSameTextDoesNotAskAgain |
| US3/AC1 | as FR-006 | sendRefusesAConsentToAnotherText |
