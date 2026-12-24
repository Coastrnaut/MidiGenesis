# Converge MG-4398
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Paths are under `src/` unless named otherwise. Every test named below is registered with the label `tier_gate` (docs test also `tier_fast`)
and Passed in `.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log`; none is in the gate's skip list. "Window test" =
`test_verb_reply_kept` (`tests/gui/test_verb_reply_kept.cpp`, the studio main window with the stand-in for Claude Code).
Entry chain: studio with Claude Code chosen → `gui/ai_connection_wiring.cpp:181`, :188 `installCliVerbTransport` → tab AI verbs / new song
with AI → `gui/cli_verb_transport.cpp` `runPreview` → send preview `gui/cli_send_preview.cpp:291-314` (consent question).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | `gui/cli_send_preview.cpp:292-294` → `qt/cli_studio_route.cpp:400-409` `consentWording`, end `%3` = `include/midigenesis/qt/cli_studio_route.h:162-164` `kAnswersKeptText` | `test_claude_cli_studio_route` (`consentWordingIsTheApprovedText`), window test `questionSaysWhereAnswersAre` (tier_gate, Passed) | "MidiGenesis stores each answer as readable text in its own data folder on this computer; it stays there when you delete the song. The song itself can also contain parts of an answer, such as the chart, even before you accept them." (both tests; equal to contracts/consent-text.md) | - |
| FR-002 | `qt/cli_studio_route.cpp:402-408` (rest of the text) | `test_claude_cli_studio_route` (whole text, letter by letter) (tier_gate, Passed) | the earlier consent text, unchanged (same test) | - |
| FR-003 | the only Claude Code send of the studio: `gui/cli_verb_transport.cpp`; answers stored below the data folder `gui/cli_verb_transport.cpp:35-40` (`projectDir`) | window test `answersAreWhereTheQuestionSays` (rows AI verbs tab, new song; after Delete in the library and after the folder is gone) (tier_gate, Passed) | as FR-001 | - |
| FR-004 | `qt/cli_studio_route.cpp:414` (consent hash over `consentWording`, MG-4374) → `hasConsent` → question again `gui/cli_send_preview.cpp:291` | window test `questionSaysWhereAnswersAre` (consent to the old text asks again) (tier_gate, Passed) | - | - |
| FR-005 | `gui/cli_send_preview.cpp:306-310` (refusal returns before `recordConsent` :311 and before any start) | window test `questionSaysWhereAnswersAre` (0 starts, 0 answers after "Do not allow"); `test_cli_send_preview` (tier_gate, Passed) | "consent.required: Claude Code was not allowed for this project; nothing was sent." (`questionSaysWhereAnswersAre`) | - |
| FR-006 | only the consent text changed; send text, limits (`ai::verbs::kRouteLimitBytes`) and answer place unchanged | `test_claude_cli_studio_route`, `test_cli_send_preview`, window test (tier_gate, Passed) | - | - |
| FR-007 | `docs/guides/privacy-security.md:169`, :231, :286, :297, :589 | `docs.guide_privacy_security` (tier_fast,tier_gate, Passed); reader | "They stay when you delete the song, with **Delete** in the library or by deleting its folder." (reader) | - |
| FR-008 | stand-in `fake_claude_cli` in the tests | all tests above (tier_gate, Passed) | - | - |
| FR-009 | Write draft `orchestration/sentence_song.cpp:139` (brief inline below 12 KB, else fingerprint); Apply → chart text kept in the song (`workspace/chart_project.cpp`) | window test `draftOfWriteHoldsTheBrief`, `appliedSongHoldsTheChartText`, `draftOfWriteHoldsTheChartText` (tier_gate, Passed) | as FR-001, second sentence | - |
| SC-001 | as FR-001 | `questionSaysWhereAnswersAre` (once, at the end) (tier_gate, Passed) | as FR-001 | - |
| SC-002 | as FR-003, FR-009 | `answersAreWhereTheQuestionSays`, `appliedSongHoldsTheChartText` (tier_gate, Passed) | - | - |
| SC-003 | Delete in the library removes the entry only | `answersAreWhereTheQuestionSays` (same file, unchanged) (tier_gate, Passed) | - | - |
| SC-004 | as FR-005 | `questionSaysWhereAnswersAre` (tier_gate, Passed) | - | - |
| SC-005 | as FR-002, FR-006, FR-008 | `test_claude_cli_studio_route`, window test (tier_gate, Passed) | - | - |

## Gaps
None
